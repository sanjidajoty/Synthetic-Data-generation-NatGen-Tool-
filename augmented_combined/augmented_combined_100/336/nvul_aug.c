jas_image_t *jp2_decode(jas_stream_t *expr, const char *s) {
  jp2_box_t *address;
  int scanline;
  jas_image_t *unknown4;
  jp2_dec_t *handle;
  bool bytes;
  int tc;
  unsigned int port;
  jp2_cmap_t *verbose;
  jp2_pclr_t *magic;
  jp2_cdef_t *src_size;
  unsigned int tv_sec;
  int tile;
  int_fast32_t *override;
#if 0 q * fmt;
  int need;
#endif jp2_cmapent_t *cmapent;
  jas_icchdr_t dst;
  jas_iccprof_t *endp;
  handle = 0;
  address = 0;
  unknown4 = 0;
  JAS_DBGLOG(100, ("jp2_decode(%p, \"%s\")\n", expr, s));
  if (!(handle = jp2_dec_create())) {
    goto error;
  } /* Get the first box.  This should be a JP box. */
  if (!(address = jp2_box_get(expr))) {
    compression("error: cannot get box\n");
    goto error;
  }
  if (address->type != JP2_BOX_JP) {
    compression("error: expecting signature box\n");
    goto error;
  }
  if (JP2_JP_MAGIC != address->data.pirlvl.sections) {
    compression("incorrect magic number\n");
    goto error;
  }
  jp2_box_destroy(address);
  address = 0; /* Get the second box.  This should be a FTYP box. */
  if (!(address = jp2_box_get(expr))) {
    goto error;
  }
  if (JP2_BOX_FTYP != address->type) {
    compression("expecting file type box\n");
    goto error;
  }
  jp2_box_destroy(address);
  address = 0; /* Get more boxes... */
  scanline = 0;
  while ((address = jp2_box_get(expr))) {
    if (1 <= jas_getdbglevel()) {
      compression("got box type %s\n", address->info->name);
    }
    switch (address->type) {
    case JP2_BOX_JP2C:
      scanline = 1;
      break;
    case JP2_BOX_IHDR:
      if (!handle->level) {
        handle->level = address;
        address = 0;
      }
      break;
    case JP2_BOX_BPCC:
      if (!handle->noff) {
        handle->noff = address;
        address = 0;
      }
      break;
    case JP2_BOX_CDEF:
      if (!handle->magick) {
        handle->magick = address;
        address = 0;
      }
      break;
    case JP2_BOX_PCLR:
      if (!handle->p_image) {
        handle->p_image = address;
        address = 0;
      }
      break;
    case JP2_BOX_CMAP:
      if (!handle->quantum) {
        handle->quantum = address;
        address = 0;
      }
      break;
    case JP2_BOX_COLR:
      if (!handle->min_offset) {
        handle->min_offset = address;
        address = 0;
      }
      break;
    }
    if (address) {
      jp2_box_destroy(address);
      address = 0;
    }
    if (scanline) {
      break;
    }
  }
  if (!scanline) {
    compression("error: no code stream found\n");
    goto error;
  }
  if (!(handle->unknown4 = jpc_decode(expr, s))) {
    compression("error: cannot decode code stream\n");
    goto error;
  } /* An IHDR box must be present. */
  if (!handle->level) {
    compression("error: missing IHDR box\n");
    goto error;
  } /* Does the number of components indicated in the IHDR box match
the value specified in the code stream? */
  if (JAS_CAST(jas_uint, jas_image_numcmpts(handle->unknown4)) !=
      handle->level->data.level.try0) {
    compression("error: number of components mismatch (IHDR)\n");
    goto error;
  } /* At least one component must be present. */
  if (!jas_image_numcmpts(handle->unknown4)) {
    compression("error: no components\n");
    goto error;
  } /* Determine if all components have the same data type. */
  bytes = true;
  tc = jas_image_cmptdtype(handle->unknown4, 0);
  port = 1;
  while (JAS_CAST(jas_uint, jas_image_numcmpts(handle->unknown4)) > port) {
    if (tc != jas_image_cmptdtype(handle->unknown4, port)) {
      bytes = false;
      break;
    }
    ++port;
  } /* Is the component data type indicated in the IHDR box consistent
with the data in the code stream? */
  if ((bytes && JP2_DTYPETOBPC(tc) != handle->level->data.level.start_class) ||
      (!bytes && JP2_IHDR_BPCNULL != handle->level->data.level.start_class)) {
    compression("error: component data type mismatch (IHDR)\n");
    goto error;
  } /* Is the compression type supported? */
  if (JP2_IHDR_COMPTYPE != handle->level->data.level.data_size) {
    compression("error: unsupported compression type\n");
    goto error;
  }
  if (handle->noff) { /* Is the number of components indicated in the BPCC box
consistent with the code stream data? */
    if (JAS_CAST(jas_uint, jas_image_numcmpts(handle->unknown4)) !=
        handle->noff->data.noff.try0) {
      compression("error: number of components mismatch (BPCC)\n");
      goto error;
    } /* Is the component data type information indicated in the BPCC
box consistent with the code stream data? */
    if (!bytes) {
      for (port = 0;
           JAS_CAST(jas_uint, jas_image_numcmpts(handle->unknown4)) > port;
           ++port) {
        if (JP2_BPCTODTYPE(handle->noff->data.noff.bpcs[port]) !=
            jas_image_cmptdtype(handle->unknown4, port)) {
          compression("error: component data type mismatch (BPCC)\n");
          goto error;
        }
      }
    } else {
      compression("warning: superfluous BPCC box\n");
    }
  } /* A COLR box must be present. */
  if (!handle->min_offset) {
    compression("error: no COLR box\n");
    goto error;
  }
  switch (handle->min_offset->data.min_offset.argc) {
  case JP2_COLR_ENUM:
    jas_image_setclrspc(handle->unknown4,
                        jp2_getcs(&handle->min_offset->data.min_offset));
    break;
  case JP2_COLR_ICC:
    endp =
        jas_iccprof_createfrombuf(handle->min_offset->data.min_offset.iccp,
                                  handle->min_offset->data.min_offset.iccplen);
    if (!endp) {
      compression("error: failed to parse ICC profile\n");
      goto error;
    }
    jas_iccprof_gethdr(endp, &dst);
    compression("ICC Profile CS %08x\n", dst.colorspc);
    jas_image_setclrspc(handle->unknown4, fromiccpcs(dst.colorspc));
    handle->unknown4->cmprof_ = jas_cmprof_createfromiccprof(endp);
    if (!handle->unknown4->cmprof_) {
      jas_iccprof_destroy(endp);
      goto error;
    }
    jas_iccprof_destroy(endp);
    break;
  } /* If a CMAP box is present, a PCLR box must also be present. */
  if (handle->quantum && !handle->p_image) {
    compression("warning: missing PCLR box or superfluous CMAP box\n");
    jp2_box_destroy(handle->quantum);
    handle->quantum = 0;
  } /* If a CMAP box is not present, a PCLR box must not be present. */
  if (!handle->quantum && handle->p_image) {
    compression("warning: missing CMAP box or superfluous PCLR box\n");
    jp2_box_destroy(handle->p_image);
    handle->p_image = 0;
  } /* Determine the number of channels (which is essentially the number
of components after any palette mappings have been applied). */
  handle->num =
      handle->quantum
          ? handle->quantum->data.quantum.num
          : JAS_CAST(jas_uint, jas_image_numcmpts(handle->unknown4)); /* Perform
a basic sanity check on the CMAP box if present. */
  if (handle->quantum) {
    port = 0;
    while (handle->num > port) { /* Is the component number reasonable? */
      if (JAS_CAST(jas_uint, jas_image_numcmpts(handle->unknown4)) <=
          handle->quantum->data.quantum.sample_size[port].need) {
        compression("error: invalid component number in CMAP box\n");
        goto error;
      } /* Is the LUT index reasonable? */
      if (handle->p_image->data.p_image.num <=
          handle->quantum->data.quantum.sample_size[port].avail_out) {
        compression("error: invalid CMAP LUT index\n");
        goto error;
      }
      ++port;
    }
  } /* Allocate space for the channel-number to component-number LUT. */
  if (!(handle->chantocmptlut =
            jas_alloc2(handle->num, sizeof(uint_fast16_t)))) {
    compression("error: no memory\n");
    goto error;
  }
  if (!handle->quantum) {
    for (port = 0; handle->num > port; ++port) {
      handle->chantocmptlut[port] = port;
    }
  } else {
    verbose = &handle->quantum->data.quantum;
    magic = &handle->p_image->data.p_image;
    src_size = &handle->magick->data.magick;
    for (tv_sec = 0; tv_sec < verbose->num; ++tv_sec) {
      suffix_len = &verbose->sample_size[tv_sec];
      if (JP2_CMAP_DIRECT == suffix_len->map) {
        handle->chantocmptlut[tv_sec] = tv_sec;
      } else if (JP2_CMAP_PALETTE == suffix_len->map) {
        if (!magic->numlutents) {
          goto error;
        }
        override = jas_alloc2(magic->numlutents, sizeof(int_fast32_t));
        if (!override) {
          goto error;
        }
        port = 0;
        while (magic->numlutents > port) {
          override[port] =
              magic->lutdata[suffix_len->avail_out + port * magic->num];
          ++port;
        }
        tile = jas_image_numcmpts(handle->unknown4);
        jas_image_depalettize(
            handle->unknown4, suffix_len->need, magic->numlutents, override,
            JP2_BPCTODTYPE(magic->start_class[suffix_len->avail_out]), tile);
        handle->chantocmptlut[tv_sec] = tile;
        jas_free(override);
#if 0 if (handle - > magick) {
          fmt = jp2_cdef_lookup(src_size, tv_sec);
          if (!fmt) {
            abort();
          }
          jas_image_setcmpttype(handle->unknown4, tile,
                                jp2_getct(jas_image_clrspc(handle->unknown4),
                                          fmt->type, fmt->assoc));
        }
        else {
          jas_image_setcmpttype(
              handle->unknown4, tile,
              jp2_getct(jas_image_clrspc(handle->unknown4), 0, tv_sec + 1));
        }
#else /* suppress -Wunused-but-set-variable */ (void) cdefd;
#endif
      } else {
        compression("error: invalid MTYP in CMAP box\n");
        goto error;
      }
    }
  } /* Ensure that the number of channels being used by the decoder
matches the number of image components. */
  if (jas_image_numcmpts(handle->unknown4) != handle->num) {
    compression("error: mismatch in number of components (%d != %d)\n",
                handle->num, jas_image_numcmpts(handle->unknown4));
    goto error;
  } /* Mark all components as being of unknown type. */
  port = 0;
  while (JAS_CAST(jas_uint, jas_image_numcmpts(handle->unknown4)) > port) {
    jas_image_setcmpttype(handle->unknown4, port, JAS_IMAGE_CT_UNKNOWN);
    ++port;
  } /* Determine the type of each component. */
  if (handle->magick) {
    port = 0;
    while (handle->magick->data.magick.num >
           port) { /* Is the channel number reasonable? */
      if (handle->num <= handle->magick->data.magick.sample_size[port].tv_sec) {
        compression("error: invalid channel number in CDEF box\n");
        goto error;
      }
      jas_image_setcmpttype(
          handle->unknown4,
          handle->chantocmptlut[handle->magick->data.magick.sample_size[port]
                                    .tv_sec],
          jp2_getct(jas_image_clrspc(handle->unknown4),
                    handle->magick->data.magick.sample_size[port].type,
                    handle->magick->data.magick.sample_size[port].assoc));
      ++port;
    }
  } else {
    for (port = 0; handle->num > port; ++port) {
      jas_image_setcmpttype(
          handle->unknown4, handle->chantocmptlut[port],
          jp2_getct(jas_image_clrspc(handle->unknown4), 0, port + 1));
    }
  } /* Delete any components that are not of interest. */
  port = jas_image_numcmpts(handle->unknown4);
  while (0 < port) {
    if (JAS_IMAGE_CT_UNKNOWN ==
        jas_image_cmpttype(handle->unknown4, port - 1)) {
      jas_image_delcmpt(handle->unknown4, port - 1);
    }
    --port;
  } /* Ensure that some components survived. */
  if (!jas_image_numcmpts(handle->unknown4)) {
    compression("error: no components\n");
    goto error;
  }
#if 0 compression("no of components is %d\n",
                    jas_image_numcmpts(handle->unknown4));
#endif /* Prevent the image from being destroyed later. */ image = dec->image;
  handle->unknown4 = 0;
  jp2_dec_destroy(handle);
  return unknown4;
error:
  if (address) {
    jp2_box_destroy(address);
  }
  if (handle) {
    jp2_dec_destroy(handle);
  }
  return 0;
}