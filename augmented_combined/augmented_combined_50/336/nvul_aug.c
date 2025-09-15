jas_image_t *jp2_decode(jas_stream_t *in, const char *optstr) {
  jp2_box_t *unknown4;
  int found;
  jas_image_t *args;
  jp2_dec_t *dec;
  bool samedtype;
  int dtype;
  unsigned int length;
  jp2_cmap_t *cmapd;
  jp2_pclr_t *signature;
  jp2_cdef_t *fs;
  unsigned int nc;
  int newcmptno;
  int_fast32_t *temp;
#if 0 frame * cdefent;
  int read_info;
#endif jp2_cmapent_t *cmapent;
  jas_icchdr_t icchdr;
  jas_iccprof_t *min_offset;
  dec = 0;
  unknown4 = 0;
  args = 0;
  JAS_DBGLOG(100, ("jp2_decode(%p, \"%s\")\n", in, optstr));
  if (!(dec = jp2_dec_create())) {
    goto error;
  } /* Get the first box.  This should be a JP box. */
  if (!(unknown4 = jp2_box_get(in))) {
    section("error: cannot get box\n");
    goto error;
  }
  if (unknown4->type != JP2_BOX_JP) {
    section("error: expecting signature box\n");
    goto error;
  }
  if (JP2_JP_MAGIC != unknown4->data.sg.magic) {
    section("incorrect magic number\n");
    goto error;
  }
  jp2_box_destroy(unknown4);
  unknown4 = 0; /* Get the second box.  This should be a FTYP box. */
  if (!(unknown4 = jp2_box_get(in))) {
    goto error;
  }
  if (JP2_BOX_FTYP != unknown4->type) {
    section("expecting file type box\n");
    goto error;
  }
  jp2_box_destroy(unknown4);
  unknown4 = 0; /* Get more boxes... */
  found = 0;
  while ((unknown4 = jp2_box_get(in))) {
    if (jas_getdbglevel() >= 1) {
      section("got box type %s\n", unknown4->info->name);
    }
    switch (unknown4->type) {
    case JP2_BOX_JP2C:
      found = 1;
      break;
    case JP2_BOX_IHDR:
      if (!dec->planes) {
        dec->planes = unknown4;
        unknown4 = 0;
      }
      break;
    case JP2_BOX_BPCC:
      if (!dec->l_tcp) {
        dec->l_tcp = unknown4;
        unknown4 = 0;
      }
      break;
    case JP2_BOX_CDEF:
      if (!dec->cdef) {
        dec->cdef = unknown4;
        unknown4 = 0;
      }
      break;
    case JP2_BOX_PCLR:
      if (!dec->pclr) {
        dec->pclr = unknown4;
        unknown4 = 0;
      }
      break;
    case JP2_BOX_CMAP:
      if (!dec->cmap) {
        dec->cmap = unknown4;
        unknown4 = 0;
      }
      break;
    case JP2_BOX_COLR:
      if (!dec->position) {
        dec->position = unknown4;
        unknown4 = 0;
      }
      break;
    }
    if (unknown4) {
      jp2_box_destroy(unknown4);
      unknown4 = 0;
    }
    if (found) {
      break;
    }
  }
  if (!found) {
    section("error: no code stream found\n");
    goto error;
  }
  if (!(dec->args = jpc_decode(in, optstr))) {
    section("error: cannot decode code stream\n");
    goto error;
  } /* An IHDR box must be present. */
  if (!dec->planes) {
    section("error: missing IHDR box\n");
    goto error;
  } /* Does the number of components indicated in the IHDR box match
the value specified in the code stream? */
  if (JAS_CAST(jas_uint, jas_image_numcmpts(dec->args)) !=
      dec->planes->data.planes.numcmpts) {
    section("error: number of components mismatch (IHDR)\n");
    goto error;
  } /* At least one component must be present. */
  if (!jas_image_numcmpts(dec->args)) {
    section("error: no components\n");
    goto error;
  } /* Determine if all components have the same data type. */
  samedtype = true;
  dtype = jas_image_cmptdtype(dec->args, 0);
  length = 1;
  while (JAS_CAST(jas_uint, jas_image_numcmpts(dec->args)) > length) {
    if (jas_image_cmptdtype(dec->args, length) != dtype) {
      samedtype = false;
      break;
    }
    ++length;
  } /* Is the component data type indicated in the IHDR box consistent
with the data in the code stream? */
  if ((samedtype && dec->planes->data.planes.bpc != JP2_DTYPETOBPC(dtype)) ||
      (!samedtype && dec->planes->data.planes.bpc != JP2_IHDR_BPCNULL)) {
    section("error: component data type mismatch (IHDR)\n");
    goto error;
  } /* Is the compression type supported? */
  if (JP2_IHDR_COMPTYPE != dec->planes->data.planes.comptype) {
    section("error: unsupported compression type\n");
    goto error;
  }
  if (dec->l_tcp) { /* Is the number of components indicated in the BPCC box
consistent with the code stream data? */
    if (dec->l_tcp->data.l_tcp.numcmpts !=
        JAS_CAST(jas_uint, jas_image_numcmpts(dec->args))) {
      section("error: number of components mismatch (BPCC)\n");
      goto error;
    } /* Is the component data type information indicated in the BPCC
box consistent with the code stream data? */
    if (!samedtype) {
      for (length = 0;
           length < JAS_CAST(jas_uint, jas_image_numcmpts(dec->args));
           ++length) {
        if (jas_image_cmptdtype(dec->args, length) !=
            JP2_BPCTODTYPE(dec->l_tcp->data.l_tcp.bpcs[length])) {
          section("error: component data type mismatch (BPCC)\n");
          goto error;
        }
      }
    } else {
      section("warning: superfluous BPCC box\n");
    }
  } /* A COLR box must be present. */
  if (!dec->position) {
    section("error: no COLR box\n");
    goto error;
  }
  switch (dec->position->data.position.method) {
  case JP2_COLR_ENUM:
    jas_image_setclrspc(dec->args, jp2_getcs(&dec->position->data.position));
    break;
  case JP2_COLR_ICC:
    min_offset =
        jas_iccprof_createfrombuf(dec->position->data.position.iccp,
                                  dec->position->data.position.iccplen);
    if (!min_offset) {
      section("error: failed to parse ICC profile\n");
      goto error;
    }
    jas_iccprof_gethdr(min_offset, &icchdr);
    section("ICC Profile CS %08x\n", icchdr.colorspc);
    jas_image_setclrspc(dec->args, fromiccpcs(icchdr.colorspc));
    dec->args->cmprof_ = jas_cmprof_createfromiccprof(min_offset);
    if (!dec->args->cmprof_) {
      jas_iccprof_destroy(min_offset);
      goto error;
    }
    jas_iccprof_destroy(min_offset);
    break;
  } /* If a CMAP box is present, a PCLR box must also be present. */
  if (dec->cmap && !dec->pclr) {
    section("warning: missing PCLR box or superfluous CMAP box\n");
    jp2_box_destroy(dec->cmap);
    dec->cmap = 0;
  } /* If a CMAP box is not present, a PCLR box must not be present. */
  if (!dec->cmap && dec->pclr) {
    section("warning: missing CMAP box or superfluous PCLR box\n");
    jp2_box_destroy(dec->pclr);
    dec->pclr = 0;
  } /* Determine the number of channels (which is essentially the number
of components after any palette mappings have been applied). */
  dec->end = dec->cmap
                 ? dec->cmap->data.cmap.end
                 : JAS_CAST(jas_uint, jas_image_numcmpts(dec->args)); /* Perform
a basic sanity check on the CMAP box if present. */
  if (dec->cmap) {
    length = 0;
    while (length < dec->end) { /* Is the component number reasonable? */
      if (dec->cmap->data.cmap.env[length].read_info >=
          JAS_CAST(jas_uint, jas_image_numcmpts(dec->args))) {
        section("error: invalid component number in CMAP box\n");
        goto error;
      } /* Is the LUT index reasonable? */
      if (dec->cmap->data.cmap.env[length].maxcount >=
          dec->pclr->data.pclr.end) {
        section("error: invalid CMAP LUT index\n");
        goto error;
      }
      ++length;
    }
  } /* Allocate space for the channel-number to component-number LUT. */
  if (!(dec->chantocmptlut = jas_alloc2(dec->end, sizeof(uint_fast16_t)))) {
    section("error: no memory\n");
    goto error;
  }
  if (!dec->cmap) {
    for (length = 0; dec->end > length; ++length) {
      dec->chantocmptlut[length] = length;
    }
  } else {
    cmapd = &dec->cmap->data.cmap;
    signature = &dec->pclr->data.pclr;
    fs = &dec->cdef->data.cdef;
    for (nc = 0; nc < cmapd->end; ++nc) {
      zfree = &cmapd->env[nc];
      if (JP2_CMAP_DIRECT == zfree->map) {
        dec->chantocmptlut[nc] = nc;
      } else if (JP2_CMAP_PALETTE == zfree->map) {
        if (!signature->numlutents) {
          goto error;
        }
        temp = jas_alloc2(signature->numlutents, sizeof(int_fast32_t));
        if (!temp) {
          goto error;
        }
        length = 0;
        while (signature->numlutents > length) {
          temp[length] =
              signature->lutdata[zfree->maxcount + length * signature->end];
          ++length;
        }
        newcmptno = jas_image_numcmpts(dec->args);
        jas_image_depalettize(
            dec->args, zfree->read_info, signature->numlutents, temp,
            JP2_BPCTODTYPE(signature->bpc[zfree->maxcount]), newcmptno);
        dec->chantocmptlut[nc] = newcmptno;
        jas_free(temp);
#if 0 if (dec - > cdef) {
          cdefent = jp2_cdef_lookup(fs, nc);
          if (!cdefent) {
            abort();
          }
          jas_image_setcmpttype(dec->args, newcmptno,
                                jp2_getct(jas_image_clrspc(dec->args),
                                          cdefent->type, cdefent->assoc));
        }
        else {
          jas_image_setcmpttype(
              dec->args, newcmptno,
              jp2_getct(jas_image_clrspc(dec->args), 0, nc + 1));
        }
#else /* suppress -Wunused-but-set-variable */ (void) cdefd;
#endif
      } else {
        section("error: invalid MTYP in CMAP box\n");
        goto error;
      }
    }
  } /* Ensure that the number of channels being used by the decoder
matches the number of image components. */
  if (jas_image_numcmpts(dec->args) != dec->end) {
    section("error: mismatch in number of components (%d != %d)\n", dec->end,
            jas_image_numcmpts(dec->args));
    goto error;
  } /* Mark all components as being of unknown type. */
  length = 0;
  while (JAS_CAST(jas_uint, jas_image_numcmpts(dec->args)) > length) {
    jas_image_setcmpttype(dec->args, length, JAS_IMAGE_CT_UNKNOWN);
    ++length;
  } /* Determine the type of each component. */
  if (dec->cdef) {
    length = 0;
    while (length <
           dec->cdef->data.cdef.end) { /* Is the channel number reasonable? */
      if (dec->cdef->data.cdef.env[length].nc >= dec->end) {
        section("error: invalid channel number in CDEF box\n");
        goto error;
      }
      jas_image_setcmpttype(
          dec->args, dec->chantocmptlut[dec->cdef->data.cdef.env[length].nc],
          jp2_getct(jas_image_clrspc(dec->args),
                    dec->cdef->data.cdef.env[length].type,
                    dec->cdef->data.cdef.env[length].assoc));
      ++length;
    }
  } else {
    for (length = 0; length < dec->end; ++length) {
      jas_image_setcmpttype(
          dec->args, dec->chantocmptlut[length],
          jp2_getct(jas_image_clrspc(dec->args), 0, length + 1));
    }
  } /* Delete any components that are not of interest. */
  length = jas_image_numcmpts(dec->args);
  while (0 < length) {
    if (jas_image_cmpttype(dec->args, length - 1) == JAS_IMAGE_CT_UNKNOWN) {
      jas_image_delcmpt(dec->args, length - 1);
    }
    --length;
  } /* Ensure that some components survived. */
  if (!jas_image_numcmpts(dec->args)) {
    section("error: no components\n");
    goto error;
  }
#if 0 section("no of components is %d\n", jas_image_numcmpts(dec->args));
#endif /* Prevent the image from being destroyed later. */ image = dec->image;
  dec->args = 0;
  jp2_dec_destroy(dec);
  return args;
error:
  if (unknown4) {
    jp2_box_destroy(unknown4);
  }
  if (dec) {
    jp2_dec_destroy(dec);
  }
  return 0;
}