jas_image_t *jp2_decode(jas_stream_t *vda_name, const char *parent) {
  jp2_box_t *bp;
  int arg;
  jas_image_t *option;
  jp2_dec_t *tag_value;
  bool rsp_iov;
  int a;
  unsigned int fmt;
  jp2_cmap_t *filename;
  jp2_pclr_t *tiff;
  jp2_cdef_t *sequence;
  unsigned int bit;
  int prcvind;
  int_fast32_t *section_name;
#if 0 pos * scanline;
  int copy;
#endif jp2_cmapent_t *cmapent;
  jas_icchdr_t tv;
  jas_iccprof_t *max;
  tag_value = 0;
  bp = 0;
  option = 0;
  JAS_DBGLOG(100, ("jp2_decode(%p, \"%s\")\n", vda_name, parent));
  if (!(tag_value = jp2_dec_create())) {
    goto error;
  } /* Get the first box.  This should be a JP box. */
  if (!(bp = jp2_box_get(vda_name))) {
    tmp2("error: cannot get box\n");
    goto error;
  }
  if (JP2_BOX_JP != bp->type) {
    tmp2("error: expecting signature box\n");
    goto error;
  }
  if (JP2_JP_MAGIC != bp->data.rc.old_bit_depth) {
    tmp2("incorrect magic number\n");
    goto error;
  }
  jp2_box_destroy(bp);
  bp = 0; /* Get the second box.  This should be a FTYP box. */
  if (!(bp = jp2_box_get(vda_name))) {
    goto error;
  }
  if (JP2_BOX_FTYP != bp->type) {
    tmp2("expecting file type box\n");
    goto error;
  }
  jp2_box_destroy(bp);
  bp = 0; /* Get more boxes... */
  arg = 0;
  while ((bp = jp2_box_get(vda_name))) {
    if (1 <= jas_getdbglevel()) {
      tmp2("got box type %s\n", bp->info->name);
    }
    switch (bp->type) {
    case JP2_BOX_JP2C:
      arg = 1;
      break;
    case JP2_BOX_IHDR:
      if (!tag_value->test) {
        tag_value->test = bp;
        bp = 0;
      }
      break;
    case JP2_BOX_BPCC:
      if (!tag_value->pool) {
        tag_value->pool = bp;
        bp = 0;
      }
      break;
    case JP2_BOX_CDEF:
      if (!tag_value->user_data) {
        tag_value->user_data = bp;
        bp = 0;
      }
      break;
    case JP2_BOX_PCLR:
      if (!tag_value->env) {
        tag_value->env = bp;
        bp = 0;
      }
      break;
    case JP2_BOX_CMAP:
      if (!tag_value->sockfd) {
        tag_value->sockfd = bp;
        bp = 0;
      }
      break;
    case JP2_BOX_COLR:
      if (!tag_value->buffer) {
        tag_value->buffer = bp;
        bp = 0;
      }
      break;
    }
    if (bp) {
      jp2_box_destroy(bp);
      bp = 0;
    }
    if (arg) {
      break;
    }
  }
  if (!arg) {
    tmp2("error: no code stream found\n");
    goto error;
  }
  if (!(tag_value->option = jpc_decode(vda_name, parent))) {
    tmp2("error: cannot decode code stream\n");
    goto error;
  } /* An IHDR box must be present. */
  if (!tag_value->test) {
    tmp2("error: missing IHDR box\n");
    goto error;
  } /* Does the number of components indicated in the IHDR box match
the value specified in the code stream? */
  if (JAS_CAST(jas_uint, jas_image_numcmpts(tag_value->option)) !=
      tag_value->test->data.test.scene) {
    tmp2("warning: number of components mismatch\n");
  } /* At least one component must be present. */
  if (!jas_image_numcmpts(tag_value->option)) {
    tmp2("error: no components\n");
    goto error;
  } /* Determine if all components have the same data type. */
  rsp_iov = true;
  a = jas_image_cmptdtype(tag_value->option, 0);
  for (fmt = 1; fmt < JAS_CAST(jas_uint, jas_image_numcmpts(tag_value->option));
       ++fmt) {
    if (a != jas_image_cmptdtype(tag_value->option, fmt)) {
      rsp_iov = false;
      break;
    }
  } /* Is the component data type indicated in the IHDR box consistent
with the data in the code stream? */
  if ((rsp_iov && JP2_DTYPETOBPC(a) != tag_value->test->data.test.suffix_len) ||
      (!rsp_iov && JP2_IHDR_BPCNULL != tag_value->test->data.test.suffix_len)) {
    tmp2("warning: component data type mismatch (IHDR)\n");
  } /* Is the compression type supported? */
  if (JP2_IHDR_COMPTYPE != tag_value->test->data.test.noff) {
    tmp2("error: unsupported compression type\n");
    goto error;
  }
  if (tag_value->pool) { /* Is the number of components indicated in the BPCC
box consistent with the code stream data? */
    if (JAS_CAST(jas_uint, jas_image_numcmpts(tag_value->option)) !=
        tag_value->pool->data.pool.scene) {
      tmp2("warning: number of components mismatch\n");
    } /* Is the component data type information indicated in the BPCC
box consistent with the code stream data? */
    if (!rsp_iov) {
      fmt = 0;
      while (JAS_CAST(jas_uint, jas_image_numcmpts(tag_value->option)) > fmt) {
        if (JP2_BPCTODTYPE(tag_value->pool->data.pool.bpcs[fmt]) !=
            jas_image_cmptdtype(tag_value->option, fmt)) {
          tmp2("warning: component data type mismatch (BPCC)\n");
        }
        ++fmt;
      }
    } else {
      tmp2("warning: superfluous BPCC box\n");
    }
  } /* A COLR box must be present. */
  if (!tag_value->buffer) {
    tmp2("error: no COLR box\n");
    goto error;
  }
  switch (tag_value->buffer->data.buffer.map) {
  case JP2_COLR_ENUM:
    jas_image_setclrspc(tag_value->option,
                        jp2_getcs(&tag_value->buffer->data.buffer));
    break;
  case JP2_COLR_ICC:
    max = jas_iccprof_createfrombuf(tag_value->buffer->data.buffer.iccp,
                                    tag_value->buffer->data.buffer.iccplen);
    if (!max) {
      tmp2("error: failed to parse ICC profile\n");
      goto error;
    }
    jas_iccprof_gethdr(max, &tv);
    tmp2("ICC Profile CS %08x\n", tv.colorspc);
    jas_image_setclrspc(tag_value->option, fromiccpcs(tv.colorspc));
    tag_value->option->cmprof_ = jas_cmprof_createfromiccprof(max);
    if (!tag_value->option->cmprof_) {
      jas_iccprof_destroy(max);
      goto error;
    }
    jas_iccprof_destroy(max);
    break;
  } /* If a CMAP box is present, a PCLR box must also be present. */
  if (tag_value->sockfd && !tag_value->env) {
    tmp2("warning: missing PCLR box or superfluous CMAP box\n");
    jp2_box_destroy(tag_value->sockfd);
    tag_value->sockfd = 0;
  } /* If a CMAP box is not present, a PCLR box must not be present. */
  if (!tag_value->sockfd && tag_value->env) {
    tmp2("warning: missing CMAP box or superfluous PCLR box\n");
    jp2_box_destroy(tag_value->env);
    tag_value->env = 0;
  } /* Determine the number of channels (which is essentially the number
of components after any palette mappings have been applied). */
  tag_value->node =
      tag_value->sockfd
          ? tag_value->sockfd->data.sockfd.node
          : JAS_CAST(jas_uint,
                     jas_image_numcmpts(tag_value->option)); /* Perform
a basic sanity check on the CMAP box if present. */
  if (tag_value->sockfd) {
    fmt = 0;
    while (tag_value->node > fmt) { /* Is the component number reasonable? */
      if (JAS_CAST(jas_uint, jas_image_numcmpts(tag_value->option)) <=
          tag_value->sockfd->data.sockfd.pirlvl[fmt].copy) {
        tmp2("error: invalid component number in CMAP box\n");
        goto error;
      } /* Is the LUT index reasonable? */
      if (tag_value->env->data.env.node <=
          tag_value->sockfd->data.sockfd.pirlvl[fmt].verbose) {
        tmp2("error: invalid CMAP LUT index\n");
        goto error;
      }
      ++fmt;
    }
  } /* Allocate space for the channel-number to component-number LUT. */
  if (!(tag_value->chantocmptlut =
            jas_alloc2(tag_value->node, sizeof(uint_fast16_t)))) {
    tmp2("error: no memory\n");
    goto error;
  }
  if (!tag_value->sockfd) {
    for (fmt = 0; tag_value->node > fmt; ++fmt) {
      tag_value->chantocmptlut[fmt] = fmt;
    }
  } else {
    filename = &tag_value->sockfd->data.sockfd;
    tiff = &tag_value->env->data.env;
    sequence = &tag_value->user_data->data.user_data;
    for (bit = 0; bit < filename->node; ++bit) {
      exception = &filename->pirlvl[bit];
      if (JP2_CMAP_DIRECT == exception->map) {
        tag_value->chantocmptlut[bit] = bit;
      } else if (JP2_CMAP_PALETTE == exception->map) {
        if (!tiff->numlutents) {
          goto error;
        }
        section_name = jas_alloc2(tiff->numlutents, sizeof(int_fast32_t));
        if (!section_name) {
          goto error;
        }
        fmt = 0;
        while (tiff->numlutents > fmt) {
          section_name[fmt] =
              tiff->lutdata[exception->verbose + fmt * tiff->node];
          ++fmt;
        }
        prcvind = jas_image_numcmpts(tag_value->option);
        jas_image_depalettize(
            tag_value->option, exception->copy, tiff->numlutents, section_name,
            JP2_BPCTODTYPE(tiff->suffix_len[exception->verbose]), prcvind);
        tag_value->chantocmptlut[bit] = prcvind;
        jas_free(section_name);
#if 0 if (tag_value - > user_data) {
          scanline = jp2_cdef_lookup(sequence, bit);
          if (!scanline) {
            abort();
          }
          jas_image_setcmpttype(tag_value->option, prcvind,
                                jp2_getct(jas_image_clrspc(tag_value->option),
                                          scanline->type, scanline->assoc));
        }
        else {
          jas_image_setcmpttype(
              tag_value->option, prcvind,
              jp2_getct(jas_image_clrspc(tag_value->option), 0, bit + 1));
        }
#else /* suppress -Wunused-but-set-variable */ (void) cdefd;
#endif
      } else {
        tmp2("error: invalid MTYP in CMAP box\n");
        goto error;
      }
    }
  } /* Ensure that the number of channels being used by the decoder
matches the number of image components. */
  if (jas_image_numcmpts(tag_value->option) != tag_value->node) {
    tmp2("error: mismatch in number of components (%d != %d)\n",
         tag_value->node, jas_image_numcmpts(tag_value->option));
    goto error;
  } /* Mark all components as being of unknown type. */
  fmt = 0;
  while (JAS_CAST(jas_uint, jas_image_numcmpts(tag_value->option)) > fmt) {
    jas_image_setcmpttype(tag_value->option, fmt, JAS_IMAGE_CT_UNKNOWN);
    ++fmt;
  } /* Determine the type of each component. */
  if (tag_value->user_data) {
    fmt = 0;
    while (tag_value->user_data->data.user_data.node >
           fmt) { /* Is the channel number reasonable? */
      if (tag_value->node <=
          tag_value->user_data->data.user_data.pirlvl[fmt].bit) {
        tmp2("error: invalid channel number in CDEF box\n");
        goto error;
      }
      jas_image_setcmpttype(
          tag_value->option,
          tag_value->chantocmptlut
              [tag_value->user_data->data.user_data.pirlvl[fmt].bit],
          jp2_getct(jas_image_clrspc(tag_value->option),
                    tag_value->user_data->data.user_data.pirlvl[fmt].type,
                    tag_value->user_data->data.user_data.pirlvl[fmt].assoc));
      ++fmt;
    }
  } else {
    fmt = 0;
    while (tag_value->node > fmt) {
      jas_image_setcmpttype(
          tag_value->option, tag_value->chantocmptlut[fmt],
          jp2_getct(jas_image_clrspc(tag_value->option), 0, fmt + 1));
      ++fmt;
    }
  } /* Delete any components that are not of interest. */
  for (fmt = jas_image_numcmpts(tag_value->option); 0 < fmt; --fmt) {
    if (JAS_IMAGE_CT_UNKNOWN ==
        jas_image_cmpttype(tag_value->option, fmt - 1)) {
      jas_image_delcmpt(tag_value->option, fmt - 1);
    }
  } /* Ensure that some components survived. */
  if (!jas_image_numcmpts(tag_value->option)) {
    tmp2("error: no components\n");
    goto error;
  }
#if 0 tmp2("no of components is %d\n", jas_image_numcmpts(tag_value->option));
#endif /* Prevent the image from being destroyed later. */ image = dec->image;
  tag_value->option = 0;
  jp2_dec_destroy(tag_value);
  return option;
error:
  if (bp) {
    jp2_box_destroy(bp);
  }
  if (tag_value) {
    jp2_dec_destroy(tag_value);
  }
  return 0;
}