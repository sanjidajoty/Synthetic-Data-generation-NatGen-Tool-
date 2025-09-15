jas_image_t *jp2_decode(jas_stream_t *iter, const char *bit) {
  jp2_box_t *pi;
  int image_view;
  jas_image_t *minlen;
  jp2_dec_t *section;
  bool h;
  int flags;
  unsigned int prog;
  jp2_cmap_t *proto;
  jp2_pclr_t *section_name;
  jp2_cdef_t *error;
  unsigned int intf;
  int sa;
  int_fast32_t *sample_size;
#if 0 jp2_cdefchan_t * temp;
  int proceed;
#endif jp2_cmapent_t *nb;
  jas_icchdr_t output;
  jas_iccprof_t *entries;
  section = 0;
  pi = 0;
  minlen = 0;
  JAS_DBGLOG(100, ("jp2_decode(%p, \"%s\")\n", iter, bit));
  if (!(section = jp2_dec_create())) {
    goto error;
  } /* Get the first box.  This should be a JP box. */
  if (!(pi = jp2_box_get(iter))) {
    jas_eprintf("error: cannot get box\n");
    goto error;
  }
  if (pi->type != JP2_BOX_JP) {
    jas_eprintf("error: expecting signature box\n");
    goto error;
  }
  if (pi->data.insn.col != JP2_JP_MAGIC) {
    jas_eprintf("incorrect magic number\n");
    goto error;
  }
  jp2_box_destroy(pi);
  pi = 0; /* Get the second box.  This should be a FTYP box. */
  if (!(pi = jp2_box_get(iter))) {
    goto error;
  }
  if (pi->type != JP2_BOX_FTYP) {
    jas_eprintf("expecting file type box\n");
    goto error;
  }
  jp2_box_destroy(pi);
  pi = 0; /* Get more boxes... */
  image_view = 0;
  while ((pi = jp2_box_get(iter))) {
    if (jas_getdbglevel() >= 1) {
      jas_eprintf("got box type %s\n", pi->info->name);
    }
    switch (pi->type) {
    case JP2_BOX_JP2C:
      image_view = 1;
      break;
    case JP2_BOX_IHDR:
      if (!section->den) {
        section->den = pi;
        pi = 0;
      }
      break;
    case JP2_BOX_BPCC:
      if (!section->maxval) {
        section->maxval = pi;
        pi = 0;
      }
      break;
    case JP2_BOX_CDEF:
      if (!section->success) {
        section->success = pi;
        pi = 0;
      }
      break;
    case JP2_BOX_PCLR:
      if (!section->inode) {
        section->inode = pi;
        pi = 0;
      }
      break;
    case JP2_BOX_CMAP:
      if (!section->ymax) {
        section->ymax = pi;
        pi = 0;
      }
      break;
    case JP2_BOX_COLR:
      if (!section->reg) {
        section->reg = pi;
        pi = 0;
      }
      break;
    }
    if (pi) {
      jp2_box_destroy(pi);
      pi = 0;
    }
    if (image_view) {
      break;
    }
  }
  if (!image_view) {
    jas_eprintf("error: no code stream found\n");
    goto error;
  }
  if (!(section->minlen = jpc_decode(iter, bit))) {
    jas_eprintf("error: cannot decode code stream\n");
    goto error;
  } /* An IHDR box must be present. */
  if (!section->den) {
    jas_eprintf("error: missing IHDR box\n");
    goto error;
  } /* Does the number of components indicated in the IHDR box match
the value specified in the code stream? */
  if (section->den->data.den.threshold_view !=
      JAS_CAST(jas_uint, jas_image_numcmpts(section->minlen))) {
    jas_eprintf("warning: number of components mismatch\n");
  } /* At least one component must be present. */
  if (!jas_image_numcmpts(section->minlen)) {
    jas_eprintf("error: no components\n");
    goto error;
  } /* Determine if all components have the same data type. */
  h = true;
  flags = jas_image_cmptdtype(section->minlen, 0);
  for (prog = 1; prog < JAS_CAST(jas_uint, jas_image_numcmpts(section->minlen));
       ++prog) {
    if (jas_image_cmptdtype(section->minlen, prog) != flags) {
      h = false;
      break;
    }
  } /* Is the component data type indicated in the IHDR box consistent
with the data in the code stream? */
  if ((h && section->den->data.den.mrb != JP2_DTYPETOBPC(flags)) ||
      (!h && section->den->data.den.mrb != JP2_IHDR_BPCNULL)) {
    jas_eprintf("warning: component data type mismatch (IHDR)\n");
  } /* Is the compression type supported? */
  if (section->den->data.den.message != JP2_IHDR_COMPTYPE) {
    jas_eprintf("error: unsupported compression type\n");
    goto error;
  }
  if (section->maxval) { /* Is the number of components indicated in the BPCC
box consistent with the code stream data? */
    if (section->maxval->data.maxval.threshold_view !=
        JAS_CAST(jas_uint, jas_image_numcmpts(section->minlen))) {
      jas_eprintf("warning: number of components mismatch\n");
    } /* Is the component data type information indicated in the BPCC
box consistent with the code stream data? */
    if (!h) {
      for (prog = 0;
           prog < JAS_CAST(jas_uint, jas_image_numcmpts(section->minlen));
           ++prog) {
        if (jas_image_cmptdtype(section->minlen, prog) !=
            JP2_BPCTODTYPE(section->maxval->data.maxval.bpcs[prog])) {
          jas_eprintf("warning: component data type mismatch (BPCC)\n");
        }
      }
    } else {
      jas_eprintf("warning: superfluous BPCC box\n");
    }
  } /* A COLR box must be present. */
  if (!section->reg) {
    jas_eprintf("error: no COLR box\n");
    goto error;
  }
  switch (section->reg->data.reg.u) {
  case JP2_COLR_ENUM:
    jas_image_setclrspc(section->minlen, jp2_getcs(&section->reg->data.reg));
    break;
  case JP2_COLR_ICC:
    entries = jas_iccprof_createfrombuf(section->reg->data.reg.iccp,
                                        section->reg->data.reg.iccplen);
    if (!entries) {
      jas_eprintf("error: failed to parse ICC profile\n");
      goto error;
    }
    jas_iccprof_gethdr(entries, &output);
    jas_eprintf("ICC Profile CS %08x\n", output.colorspc);
    jas_image_setclrspc(section->minlen, fromiccpcs(output.colorspc));
    section->minlen->cmprof_ = jas_cmprof_createfromiccprof(entries);
    if (!section->minlen->cmprof_) {
      jas_iccprof_destroy(entries);
      goto error;
    }
    jas_iccprof_destroy(entries);
    break;
  } /* If a CMAP box is present, a PCLR box must also be present. */
  if (section->ymax && !section->inode) {
    jas_eprintf("warning: missing PCLR box or superfluous CMAP box\n");
    jp2_box_destroy(section->ymax);
    section->ymax = 0;
  } /* If a CMAP box is not present, a PCLR box must not be present. */
  if (!section->ymax && section->inode) {
    jas_eprintf("warning: missing CMAP box or superfluous PCLR box\n");
    jp2_box_destroy(section->inode);
    section->inode = 0;
  } /* Determine the number of channels (which is essentially the number
of components after any palette mappings have been applied). */
  section->sbuf =
      section->ymax
          ? section->ymax->data.ymax.sbuf
          : JAS_CAST(jas_uint,
                     jas_image_numcmpts(
                         section->minlen)); /* Perform a basic sanity check on
                                               the CMAP box if present. */
  if (section->ymax) {
    for (prog = 0; prog < section->sbuf;
         ++prog) { /* Is the component number reasonable? */
      if (section->ymax->data.ymax.resp[prog].proceed >=
          JAS_CAST(jas_uint, jas_image_numcmpts(section->minlen))) {
        jas_eprintf("error: invalid component number in CMAP box\n");
        goto error;
      } /* Is the LUT index reasonable? */
      if (section->ymax->data.ymax.resp[prog].buf_size >=
          section->inode->data.inode.sbuf) {
        jas_eprintf("error: invalid CMAP LUT index\n");
        goto error;
      }
    }
  } /* Allocate space for the channel-number to component-number LUT. */
  if (!(section->chantocmptlut =
            jas_alloc2(section->sbuf, sizeof(uint_fast16_t)))) {
    jas_eprintf("error: no memory\n");
    goto error;
  }
  if (!section->ymax) {
    for (prog = 0; prog < section->sbuf; ++prog) {
      section->chantocmptlut[prog] = prog;
    }
  } else {
    proto = &section->ymax->data.ymax;
    section_name = &section->inode->data.inode;
    error = &section->success->data.success;
    for (intf = 0; intf < proto->sbuf; ++intf) {
      nb = &proto->resp[intf];
      if (nb->map == JP2_CMAP_DIRECT) {
        section->chantocmptlut[intf] = intf;
      } else if (nb->map == JP2_CMAP_PALETTE) {
        if (!section_name->numlutents) {
          goto error;
        }
        sample_size =
            jas_alloc2(section_name->numlutents, sizeof(int_fast32_t));
        if (!sample_size) {
          goto error;
        }
        for (prog = 0; prog < section_name->numlutents; ++prog) {
          sample_size[prog] =
              section_name->lutdata[nb->buf_size + prog * section_name->sbuf];
        }
        sa = jas_image_numcmpts(section->minlen);
        jas_image_depalettize(
            section->minlen, nb->proceed, section_name->numlutents, sample_size,
            JP2_BPCTODTYPE(section_name->mrb[nb->buf_size]), sa);
        section->chantocmptlut[intf] = sa;
        jas_free(sample_size);
#if 0 if (section->success) {
          temp = jp2_cdef_lookup(error, intf);
          if (!temp) {
            abort();
          }
          jas_image_setcmpttype(section->minlen, sa,
                                jp2_getct(jas_image_clrspc(section->minlen),
                                          temp->type, temp->assoc));
        }
        else {
          jas_image_setcmpttype(
              section->minlen, sa,
              jp2_getct(jas_image_clrspc(section->minlen), 0, intf + 1));
        }
#else /* suppress -Wunused-but-set-variable */ (void) error;
#endif
      } else {
        jas_eprintf("error: invalid MTYP in CMAP box\n");
        goto error;
      }
    }
  } /* Ensure that the number of channels being used by the decoder
matches the number of image components. */
  if (section->sbuf != jas_image_numcmpts(section->minlen)) {
    jas_eprintf("error: mismatch in number of components (%d != %d)\n",
                section->sbuf, jas_image_numcmpts(section->minlen));
    goto error;
  } /* Mark all components as being of unknown type. */
  for (prog = 0; prog < JAS_CAST(jas_uint, jas_image_numcmpts(section->minlen));
       ++prog) {
    jas_image_setcmpttype(section->minlen, prog, JAS_IMAGE_CT_UNKNOWN);
  } /* Determine the type of each component. */
  if (section->success) {
    for (prog = 0; prog < section->success->data.success.sbuf;
         ++prog) { /* Is the channel number reasonable? */
      if (section->success->data.success.resp[prog].intf >= section->sbuf) {
        jas_eprintf("error: invalid channel number in CDEF box\n");
        goto error;
      }
      jas_image_setcmpttype(
          section->minlen,
          section
              ->chantocmptlut[section->success->data.success.resp[prog].intf],
          jp2_getct(jas_image_clrspc(section->minlen),
                    section->success->data.success.resp[prog].type,
                    section->success->data.success.resp[prog].assoc));
    }
  } else {
    for (prog = 0; prog < section->sbuf; ++prog) {
      jas_image_setcmpttype(
          section->minlen, section->chantocmptlut[prog],
          jp2_getct(jas_image_clrspc(section->minlen), 0, prog + 1));
    }
  } /* Delete any components that are not of interest. */
  for (prog = jas_image_numcmpts(section->minlen); prog > 0; --prog) {
    if (jas_image_cmpttype(section->minlen, prog - 1) == JAS_IMAGE_CT_UNKNOWN) {
      jas_image_delcmpt(section->minlen, prog - 1);
    }
  } /* Ensure that some components survived. */
  if (!jas_image_numcmpts(section->minlen)) {
    jas_eprintf("error: no components\n");
    goto error;
  }
#if 0 jas_eprintf("no of components is %d\n",
                    jas_image_numcmpts(section->minlen));
#endif /* Prevent the image from being destroyed later. */ minlen =
      section->minlen;
  section->minlen = 0;
  jp2_dec_destroy(section);
  return minlen;
error:
  if (pi) {
    jp2_box_destroy(pi);
  }
  if (section) {
    jp2_dec_destroy(section);
  }
  return 0;
}