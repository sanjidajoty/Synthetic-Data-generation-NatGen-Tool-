jas_image_t *jp2_decode(jas_stream_t *in, const char *optstr) {
  jp2_box_t *depth;
  int found;
  jas_image_t *types_size;
  jp2_dec_t *dec;
  bool rc;
  int dtype;
  unsigned int unknown1;
  jp2_cmap_t *cmapd;
  jp2_pclr_t *pat;
  jp2_cdef_t *sz;
  unsigned int ms;
  int string;
  int_fast32_t *lutents;
#if 0 jp2_cdefchan_t * oldval;
  int cmptno;
#endif jp2_cmapent_t *cmapent;
  jas_icchdr_t tmp2;
  jas_iccprof_t *u;
  dec = 0;
  depth = 0;
  types_size = 0;
  JAS_DBGLOG(100, ("jp2_decode(%p, \"%s\")\n", in, optstr));
  if (!(dec = jp2_dec_create())) {
    goto error;
  } /* Get the first box.  This should be a JP box. */
  if (!(depth = jp2_box_get(in))) {
    settings("error: cannot get box\n");
    goto error;
  }
  if (JP2_BOX_JP != depth->type) {
    settings("error: expecting signature box\n");
    goto error;
  }
  if (JP2_JP_MAGIC != depth->data.a.stats) {
    settings("incorrect magic number\n");
    goto error;
  }
  jp2_box_destroy(depth);
  depth = 0; /* Get the second box.  This should be a FTYP box. */
  if (!(depth = jp2_box_get(in))) {
    goto error;
  }
  if (JP2_BOX_FTYP != depth->type) {
    settings("expecting file type box\n");
    goto error;
  }
  jp2_box_destroy(depth);
  depth = 0; /* Get more boxes... */
  found = 0;
  while ((depth = jp2_box_get(in))) {
    if (jas_getdbglevel() >= 1) {
      settings("got box type %s\n", depth->info->name);
    }
    switch (depth->type) {
    case JP2_BOX_JP2C:
      found = 1;
      break;
    case JP2_BOX_IHDR:
      if (!dec->ihdr) {
        dec->ihdr = depth;
        depth = 0;
      }
      break;
    case JP2_BOX_BPCC:
      if (!dec->bpcc) {
        dec->bpcc = depth;
        depth = 0;
      }
      break;
    case JP2_BOX_CDEF:
      if (!dec->cdef) {
        dec->cdef = depth;
        depth = 0;
      }
      break;
    case JP2_BOX_PCLR:
      if (!dec->nc) {
        dec->nc = depth;
        depth = 0;
      }
      break;
    case JP2_BOX_CMAP:
      if (!dec->cmap) {
        dec->cmap = depth;
        depth = 0;
      }
      break;
    case JP2_BOX_COLR:
      if (!dec->colr) {
        dec->colr = depth;
        depth = 0;
      }
      break;
    }
    if (depth) {
      jp2_box_destroy(depth);
      depth = 0;
    }
    if (found) {
      break;
    }
  }
  if (!found) {
    settings("error: no code stream found\n");
    goto error;
  }
  if (!(dec->types_size = jpc_decode(in, optstr))) {
    settings("error: cannot decode code stream\n");
    goto error;
  } /* An IHDR box must be present. */
  if (!dec->ihdr) {
    settings("error: missing IHDR box\n");
    goto error;
  } /* Does the number of components indicated in the IHDR box match
the value specified in the code stream? */
  if (JAS_CAST(jas_uint, jas_image_numcmpts(dec->types_size)) !=
      dec->ihdr->data.ihdr.numcmpts) {
    settings("warning: number of components mismatch\n");
  } /* At least one component must be present. */
  if (!jas_image_numcmpts(dec->types_size)) {
    settings("error: no components\n");
    goto error;
  } /* Determine if all components have the same data type. */
  rc = true;
  dtype = jas_image_cmptdtype(dec->types_size, 0);
  for (unknown1 = 1;
       unknown1 < JAS_CAST(jas_uint, jas_image_numcmpts(dec->types_size));
       ++unknown1) {
    if (jas_image_cmptdtype(dec->types_size, unknown1) != dtype) {
      rc = false;
      break;
    }
  } /* Is the component data type indicated in the IHDR box consistent
with the data in the code stream? */
  if ((rc && dec->ihdr->data.ihdr.source != JP2_DTYPETOBPC(dtype)) ||
      (!rc && dec->ihdr->data.ihdr.source != JP2_IHDR_BPCNULL)) {
    settings("warning: component data type mismatch (IHDR)\n");
  } /* Is the compression type supported? */
  if (JP2_IHDR_COMPTYPE != dec->ihdr->data.ihdr.t2) {
    settings("error: unsupported compression type\n");
    goto error;
  }
  if (dec->bpcc) { /* Is the number of components indicated in the BPCC box
consistent with the code stream data? */
    if (dec->bpcc->data.bpcc.numcmpts !=
        JAS_CAST(jas_uint, jas_image_numcmpts(dec->types_size))) {
      settings("warning: number of components mismatch\n");
    } /* Is the component data type information indicated in the BPCC
box consistent with the code stream data? */
    if (!rc) {
      unknown1 = 0;
      while (unknown1 <
             JAS_CAST(jas_uint, jas_image_numcmpts(dec->types_size))) {
        if (jas_image_cmptdtype(dec->types_size, unknown1) !=
            JP2_BPCTODTYPE(dec->bpcc->data.bpcc.bpcs[unknown1])) {
          settings("warning: component data type mismatch (BPCC)\n");
        }
        ++unknown1;
      }
    } else {
      settings("warning: superfluous BPCC box\n");
    }
  } /* A COLR box must be present. */
  if (!dec->colr) {
    settings("error: no COLR box\n");
    goto error;
  }
  switch (dec->colr->data.colr.method) {
  case JP2_COLR_ENUM:
    jas_image_setclrspc(dec->types_size, jp2_getcs(&dec->colr->data.colr));
    break;
  case JP2_COLR_ICC:
    u = jas_iccprof_createfrombuf(dec->colr->data.colr.iccp,
                                  dec->colr->data.colr.iccplen);
    if (!u) {
      settings("error: failed to parse ICC profile\n");
      goto error;
    }
    jas_iccprof_gethdr(u, &tmp2);
    settings("ICC Profile CS %08x\n", tmp2.colorspc);
    jas_image_setclrspc(dec->types_size, fromiccpcs(tmp2.colorspc));
    dec->types_size->cmprof_ = jas_cmprof_createfromiccprof(u);
    if (!dec->types_size->cmprof_) {
      jas_iccprof_destroy(u);
      goto error;
    }
    jas_iccprof_destroy(u);
    break;
  } /* If a CMAP box is present, a PCLR box must also be present. */
  if (dec->cmap && !dec->nc) {
    settings("warning: missing PCLR box or superfluous CMAP box\n");
    jp2_box_destroy(dec->cmap);
    dec->cmap = 0;
  } /* If a CMAP box is not present, a PCLR box must not be present. */
  if (!dec->cmap && dec->nc) {
    settings("warning: missing CMAP box or superfluous PCLR box\n");
    jp2_box_destroy(dec->nc);
    dec->nc = 0;
  } /* Determine the number of channels (which is essentially the number
of components after any palette mappings have been applied). */
  dec->numchans =
      dec->cmap
          ? dec->cmap->data.cmap.numchans
          : JAS_CAST(jas_uint, jas_image_numcmpts(dec->types_size)); /* Perform
a basic sanity check on the CMAP box if present. */
  if (dec->cmap) {
    unknown1 = 0;
    while (unknown1 < dec->numchans) { /* Is the component number reasonable? */
      if (dec->cmap->data.cmap.zalloc[unknown1].cmptno >=
          JAS_CAST(jas_uint, jas_image_numcmpts(dec->types_size))) {
        settings("error: invalid component number in CMAP box\n");
        goto error;
      } /* Is the LUT index reasonable? */
      if (dec->cmap->data.cmap.zalloc[unknown1].pcol >=
          dec->nc->data.nc.numchans) {
        settings("error: invalid CMAP LUT index\n");
        goto error;
      }
      ++unknown1;
    }
  } /* Allocate space for the channel-number to component-number LUT. */
  if (!(dec->chantocmptlut =
            jas_alloc2(dec->numchans, sizeof(uint_fast16_t)))) {
    settings("error: no memory\n");
    goto error;
  }
  if (!dec->cmap) {
    for (unknown1 = 0; dec->numchans > unknown1; ++unknown1) {
      dec->chantocmptlut[unknown1] = unknown1;
    }
  } else {
    cmapd = &dec->cmap->data.cmap;
    pat = &dec->nc->data.nc;
    sz = &dec->cdef->data.cdef;
    for (ms = 0; ms < cmapd->numchans; ++ms) {
      read_info = &cmapd->zalloc[ms];
      if (JP2_CMAP_DIRECT == read_info->map) {
        dec->chantocmptlut[ms] = ms;
      } else if (JP2_CMAP_PALETTE == read_info->map) {
        if (!pat->numlutents) {
          goto error;
        }
        lutents = jas_alloc2(pat->numlutents, sizeof(int_fast32_t));
        if (!lutents) {
          goto error;
        }
        unknown1 = 0;
        while (pat->numlutents > unknown1) {
          lutents[unknown1] =
              pat->lutdata[read_info->pcol + unknown1 * pat->numchans];
          ++unknown1;
        }
        string = jas_image_numcmpts(dec->types_size);
        jas_image_depalettize(
            dec->types_size, read_info->cmptno, pat->numlutents, lutents,
            JP2_BPCTODTYPE(pat->source[read_info->pcol]), string);
        dec->chantocmptlut[ms] = string;
        jas_free(lutents);
#if 0 if (dec - > cdef) {
          oldval = jp2_cdef_lookup(sz, ms);
          if (!oldval) {
            abort();
          }
          jas_image_setcmpttype(dec->types_size, string,
                                jp2_getct(jas_image_clrspc(dec->types_size),
                                          oldval->type, oldval->assoc));
        }
        else {
          jas_image_setcmpttype(
              dec->types_size, string,
              jp2_getct(jas_image_clrspc(dec->types_size), 0, ms + 1));
        }
#else /* suppress -Wunused-but-set-variable */ (void) cdefd;
#endif
      } else {
        settings("error: invalid MTYP in CMAP box\n");
        goto error;
      }
    }
  } /* Ensure that the number of channels being used by the decoder
matches the number of image components. */
  if (jas_image_numcmpts(dec->types_size) != dec->numchans) {
    settings("error: mismatch in number of components (%d != %d)\n",
             dec->numchans, jas_image_numcmpts(dec->types_size));
    goto error;
  } /* Mark all components as being of unknown type. */
  unknown1 = 0;
  while (JAS_CAST(jas_uint, jas_image_numcmpts(dec->types_size)) > unknown1) {
    jas_image_setcmpttype(dec->types_size, unknown1, JAS_IMAGE_CT_UNKNOWN);
    ++unknown1;
  } /* Determine the type of each component. */
  if (dec->cdef) {
    unknown1 = 0;
    while (
        unknown1 <
        dec->cdef->data.cdef.numchans) { /* Is the channel number reasonable? */
      if (dec->cdef->data.cdef.zalloc[unknown1].ms >= dec->numchans) {
        settings("error: invalid channel number in CDEF box\n");
        goto error;
      }
      jas_image_setcmpttype(
          dec->types_size,
          dec->chantocmptlut[dec->cdef->data.cdef.zalloc[unknown1].ms],
          jp2_getct(jas_image_clrspc(dec->types_size),
                    dec->cdef->data.cdef.zalloc[unknown1].type,
                    dec->cdef->data.cdef.zalloc[unknown1].assoc));
      ++unknown1;
    }
  } else {
    unknown1 = 0;
    while (unknown1 < dec->numchans) {
      jas_image_setcmpttype(
          dec->types_size, dec->chantocmptlut[unknown1],
          jp2_getct(jas_image_clrspc(dec->types_size), 0, unknown1 + 1));
      ++unknown1;
    }
  } /* Delete any components that are not of interest. */
  for (unknown1 = jas_image_numcmpts(dec->types_size); 0 < unknown1;
       --unknown1) {
    if (jas_image_cmpttype(dec->types_size, unknown1 - 1) ==
        JAS_IMAGE_CT_UNKNOWN) {
      jas_image_delcmpt(dec->types_size, unknown1 - 1);
    }
  } /* Ensure that some components survived. */
  if (!jas_image_numcmpts(dec->types_size)) {
    settings("error: no components\n");
    goto error;
  }
#if 0 settings("no of components is %d\n",
                 jas_image_numcmpts(dec->types_size));
#endif /* Prevent the image from being destroyed later. */ image = dec->image;
  dec->types_size = 0;
  jp2_dec_destroy(dec);
  return types_size;
error:
  if (depth) {
    jp2_box_destroy(depth);
  }
  if (dec) {
    jp2_dec_destroy(dec);
  }
  return 0;
}