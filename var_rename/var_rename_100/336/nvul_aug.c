jas_image_t *jp2_decode(jas_stream_t *rv, const char *psd_info) {
  jp2_box_t *length;
  int passwd;
  jas_image_t *need;
  jp2_dec_t *input;
  bool col;
  int bpp;
  unsigned int clone_info;
  jp2_cmap_t *ic;
  jp2_pclr_t *version;
  jp2_cdef_t *expr;
  unsigned int type;
  int link_section_name;
  int_fast32_t *c;
#if 0 jp2_cdefchan_t * compact_pixels;
  int progress;
#endif jp2_cmapent_t *unpack_streams;
  jas_icchdr_t frame;
  jas_iccprof_t *read_info;
  input = 0;
  length = 0;
  need = 0;
  JAS_DBGLOG(100, ("jp2_decode(%p, \"%s\")\n", rv, psd_info));
  if (!(input = jp2_dec_create())) {
    goto error;
  } /* Get the first box.  This should be a JP box. */
  if (!(length = jp2_box_get(rv))) {
    jas_eprintf("error: cannot get box\n");
    goto error;
  }
  if (length->type != JP2_BOX_JP) {
    jas_eprintf("error: expecting signature box\n");
    goto error;
  }
  if (length->data.ses.ii != JP2_JP_MAGIC) {
    jas_eprintf("incorrect magic number\n");
    goto error;
  }
  jp2_box_destroy(length);
  length = 0; /* Get the second box.  This should be a FTYP box. */
  if (!(length = jp2_box_get(rv))) {
    goto error;
  }
  if (length->type != JP2_BOX_FTYP) {
    jas_eprintf("expecting file type box\n");
    goto error;
  }
  jp2_box_destroy(length);
  length = 0; /* Get more boxes... */
  passwd = 0;
  while ((length = jp2_box_get(rv))) {
    if (jas_getdbglevel() >= 1) {
      jas_eprintf("got box type %s\n", length->info->name);
    }
    switch (length->type) {
    case JP2_BOX_JP2C:
      passwd = 1;
      break;
    case JP2_BOX_IHDR:
      if (!input->mode) {
        input->mode = length;
        length = 0;
      }
      break;
    case JP2_BOX_BPCC:
      if (!input->env) {
        input->env = length;
        length = 0;
      }
      break;
    case JP2_BOX_CDEF:
      if (!input->pmt) {
        input->pmt = length;
        length = 0;
      }
      break;
    case JP2_BOX_PCLR:
      if (!input->file_size) {
        input->file_size = length;
        length = 0;
      }
      break;
    case JP2_BOX_CMAP:
      if (!input->pages) {
        input->pages = length;
        length = 0;
      }
      break;
    case JP2_BOX_COLR:
      if (!input->key) {
        input->key = length;
        length = 0;
      }
      break;
    }
    if (length) {
      jp2_box_destroy(length);
      length = 0;
    }
    if (passwd) {
      break;
    }
  }
  if (!passwd) {
    jas_eprintf("error: no code stream found\n");
    goto error;
  }
  if (!(input->need = jpc_decode(rv, psd_info))) {
    jas_eprintf("error: cannot decode code stream\n");
    goto error;
  } /* An IHDR box must be present. */
  if (!input->mode) {
    jas_eprintf("error: missing IHDR box\n");
    goto error;
  } /* Does the number of components indicated in the IHDR box match
the value specified in the code stream? */
  if (input->mode->data.mode.sin_port !=
      JAS_CAST(jas_uint, jas_image_numcmpts(input->need))) {
    jas_eprintf("error: number of components mismatch (IHDR)\n");
    goto error;
  } /* At least one component must be present. */
  if (!jas_image_numcmpts(input->need)) {
    jas_eprintf("error: no components\n");
    goto error;
  } /* Determine if all components have the same data type. */
  col = true;
  bpp = jas_image_cmptdtype(input->need, 0);
  for (clone_info = 1;
       clone_info < JAS_CAST(jas_uint, jas_image_numcmpts(input->need));
       ++clone_info) {
    if (jas_image_cmptdtype(input->need, clone_info) != bpp) {
      col = false;
      break;
    }
  } /* Is the component data type indicated in the IHDR box consistent
with the data in the code stream? */
  if ((col && input->mode->data.mode.ret != JP2_DTYPETOBPC(bpp)) ||
      (!col && input->mode->data.mode.ret != JP2_IHDR_BPCNULL)) {
    jas_eprintf("error: component data type mismatch (IHDR)\n");
    goto error;
  } /* Is the compression type supported? */
  if (input->mode->data.mode.proto != JP2_IHDR_COMPTYPE) {
    jas_eprintf("error: unsupported compression type\n");
    goto error;
  }
  if (input->env) { /* Is the number of components indicated in the BPCC box
consistent with the code stream data? */
    if (input->env->data.env.sin_port !=
        JAS_CAST(jas_uint, jas_image_numcmpts(input->need))) {
      jas_eprintf("error: number of components mismatch (BPCC)\n");
      goto error;
    } /* Is the component data type information indicated in the BPCC
box consistent with the code stream data? */
    if (!col) {
      for (clone_info = 0;
           clone_info < JAS_CAST(jas_uint, jas_image_numcmpts(input->need));
           ++clone_info) {
        if (jas_image_cmptdtype(input->need, clone_info) !=
            JP2_BPCTODTYPE(input->env->data.env.bpcs[clone_info])) {
          jas_eprintf("error: component data type mismatch (BPCC)\n");
          goto error;
        }
      }
    } else {
      jas_eprintf("warning: superfluous BPCC box\n");
    }
  } /* A COLR box must be present. */
  if (!input->key) {
    jas_eprintf("error: no COLR box\n");
    goto error;
  }
  switch (input->key->data.key.client) {
  case JP2_COLR_ENUM:
    jas_image_setclrspc(input->need, jp2_getcs(&input->key->data.key));
    break;
  case JP2_COLR_ICC:
    read_info = jas_iccprof_createfrombuf(input->key->data.key.iccp,
                                          input->key->data.key.iccplen);
    if (!read_info) {
      jas_eprintf("error: failed to parse ICC profile\n");
      goto error;
    }
    jas_iccprof_gethdr(read_info, &frame);
    jas_eprintf("ICC Profile CS %08x\n", frame.colorspc);
    jas_image_setclrspc(input->need, fromiccpcs(frame.colorspc));
    input->need->cmprof_ = jas_cmprof_createfromiccprof(read_info);
    if (!input->need->cmprof_) {
      jas_iccprof_destroy(read_info);
      goto error;
    }
    jas_iccprof_destroy(read_info);
    break;
  } /* If a CMAP box is present, a PCLR box must also be present. */
  if (input->pages && !input->file_size) {
    jas_eprintf("warning: missing PCLR box or superfluous CMAP box\n");
    jp2_box_destroy(input->pages);
    input->pages = 0;
  } /* If a CMAP box is not present, a PCLR box must not be present. */
  if (!input->pages && input->file_size) {
    jas_eprintf("warning: missing CMAP box or superfluous PCLR box\n");
    jp2_box_destroy(input->file_size);
    input->file_size = 0;
  } /* Determine the number of channels (which is essentially the number
of components after any palette mappings have been applied). */
  input->attr =
      input->pages
          ? input->pages->data.pages.attr
          : JAS_CAST(jas_uint,
                     jas_image_numcmpts(
                         input->need)); /* Perform a basic sanity check on the
                                           CMAP box if present. */
  if (input->pages) {
    for (clone_info = 0; clone_info < input->attr;
         ++clone_info) { /* Is the component number reasonable? */
      if (input->pages->data.pages.mean[clone_info].progress >=
          JAS_CAST(jas_uint, jas_image_numcmpts(input->need))) {
        jas_eprintf("error: invalid component number in CMAP box\n");
        goto error;
      } /* Is the LUT index reasonable? */
      if (input->pages->data.pages.mean[clone_info].white_point >=
          input->file_size->data.file_size.attr) {
        jas_eprintf("error: invalid CMAP LUT index\n");
        goto error;
      }
    }
  } /* Allocate space for the channel-number to component-number LUT. */
  if (!(input->chantocmptlut =
            jas_alloc2(input->attr, sizeof(uint_fast16_t)))) {
    jas_eprintf("error: no memory\n");
    goto error;
  }
  if (!input->pages) {
    for (clone_info = 0; clone_info < input->attr; ++clone_info) {
      input->chantocmptlut[clone_info] = clone_info;
    }
  } else {
    ic = &input->pages->data.pages;
    version = &input->file_size->data.file_size;
    expr = &input->pmt->data.pmt;
    for (type = 0; type < ic->attr; ++type) {
      unpack_streams = &ic->mean[type];
      if (unpack_streams->map == JP2_CMAP_DIRECT) {
        input->chantocmptlut[type] = type;
      } else if (unpack_streams->map == JP2_CMAP_PALETTE) {
        if (!version->numlutents) {
          goto error;
        }
        c = jas_alloc2(version->numlutents, sizeof(int_fast32_t));
        if (!c) {
          goto error;
        }
        for (clone_info = 0; clone_info < version->numlutents; ++clone_info) {
          c[clone_info] = version->lutdata[unpack_streams->white_point +
                                           clone_info * version->attr];
        }
        link_section_name = jas_image_numcmpts(input->need);
        jas_image_depalettize(
            input->need, unpack_streams->progress, version->numlutents, c,
            JP2_BPCTODTYPE(version->ret[unpack_streams->white_point]),
            link_section_name);
        input->chantocmptlut[type] = link_section_name;
        jas_free(c);
#if 0 if (input->pmt) {
          compact_pixels = jp2_cdef_lookup(expr, type);
          if (!compact_pixels) {
            abort();
          }
          jas_image_setcmpttype(input->need, link_section_name,
                                jp2_getct(jas_image_clrspc(input->need),
                                          compact_pixels->type,
                                          compact_pixels->assoc));
        }
        else {
          jas_image_setcmpttype(
              input->need, link_section_name,
              jp2_getct(jas_image_clrspc(input->need), 0, type + 1));
        }
#else /* suppress -Wunused-but-set-variable */ (void) expr;
#endif
      } else {
        jas_eprintf("error: invalid MTYP in CMAP box\n");
        goto error;
      }
    }
  } /* Ensure that the number of channels being used by the decoder
matches the number of image components. */
  if (input->attr != jas_image_numcmpts(input->need)) {
    jas_eprintf("error: mismatch in number of components (%d != %d)\n",
                input->attr, jas_image_numcmpts(input->need));
    goto error;
  } /* Mark all components as being of unknown type. */
  for (clone_info = 0;
       clone_info < JAS_CAST(jas_uint, jas_image_numcmpts(input->need));
       ++clone_info) {
    jas_image_setcmpttype(input->need, clone_info, JAS_IMAGE_CT_UNKNOWN);
  } /* Determine the type of each component. */
  if (input->pmt) {
    for (clone_info = 0; clone_info < input->pmt->data.pmt.attr;
         ++clone_info) { /* Is the channel number reasonable? */
      if (input->pmt->data.pmt.mean[clone_info].type >= input->attr) {
        jas_eprintf("error: invalid channel number in CDEF box\n");
        goto error;
      }
      jas_image_setcmpttype(
          input->need,
          input->chantocmptlut[input->pmt->data.pmt.mean[clone_info].type],
          jp2_getct(jas_image_clrspc(input->need),
                    input->pmt->data.pmt.mean[clone_info].type,
                    input->pmt->data.pmt.mean[clone_info].assoc));
    }
  } else {
    for (clone_info = 0; clone_info < input->attr; ++clone_info) {
      jas_image_setcmpttype(
          input->need, input->chantocmptlut[clone_info],
          jp2_getct(jas_image_clrspc(input->need), 0, clone_info + 1));
    }
  } /* Delete any components that are not of interest. */
  for (clone_info = jas_image_numcmpts(input->need); clone_info > 0;
       --clone_info) {
    if (jas_image_cmpttype(input->need, clone_info - 1) ==
        JAS_IMAGE_CT_UNKNOWN) {
      jas_image_delcmpt(input->need, clone_info - 1);
    }
  } /* Ensure that some components survived. */
  if (!jas_image_numcmpts(input->need)) {
    jas_eprintf("error: no components\n");
    goto error;
  }
#if 0 jas_eprintf("no of components is %d\n",
                    jas_image_numcmpts(input->need));
#endif /* Prevent the image from being destroyed later. */ need = input->need;
  input->need = 0;
  jp2_dec_destroy(input);
  return need;
error:
  if (length) {
    jp2_box_destroy(length);
  }
  if (input) {
    jp2_dec_destroy(input);
  }
  return 0;
}