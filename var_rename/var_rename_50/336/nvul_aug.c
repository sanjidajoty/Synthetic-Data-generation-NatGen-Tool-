jas_image_t *jp2_decode(jas_stream_t *in, const char *optstr) {
  jp2_box_t *suffix_len;
  int found;
  jas_image_t *__user;
  jp2_dec_t *dec;
  bool m;
  int dtype;
  unsigned int h;
  jp2_cmap_t *psd_info;
  jp2_pclr_t *si;
  jp2_cdef_t *source;
  unsigned int channo;
  int newcmptno;
  int_fast32_t *lutents;
#if 0 jp2_cdefchan_t * red_primary;
  int cmptno;
#endif jp2_cmapent_t *entry;
  jas_icchdr_t icchdr;
  jas_iccprof_t *pid;
  dec = 0;
  suffix_len = 0;
  __user = 0;
  JAS_DBGLOG(100, ("jp2_decode(%p, \"%s\")\n", in, optstr));
  if (!(dec = jp2_dec_create())) {
    goto error;
  } /* Get the first box.  This should be a JP box. */
  if (!(suffix_len = jp2_box_get(in))) {
    jas_eprintf("error: cannot get box\n");
    goto error;
  }
  if (suffix_len->type != JP2_BOX_JP) {
    jas_eprintf("error: expecting signature box\n");
    goto error;
  }
  if (suffix_len->data.jp.priv != JP2_JP_MAGIC) {
    jas_eprintf("incorrect magic number\n");
    goto error;
  }
  jp2_box_destroy(suffix_len);
  suffix_len = 0; /* Get the second box.  This should be a FTYP box. */
  if (!(suffix_len = jp2_box_get(in))) {
    goto error;
  }
  if (suffix_len->type != JP2_BOX_FTYP) {
    jas_eprintf("expecting file type box\n");
    goto error;
  }
  jp2_box_destroy(suffix_len);
  suffix_len = 0; /* Get more boxes... */
  found = 0;
  while ((suffix_len = jp2_box_get(in))) {
    if (jas_getdbglevel() >= 1) {
      jas_eprintf("got box type %s\n", suffix_len->info->name);
    }
    switch (suffix_len->type) {
    case JP2_BOX_JP2C:
      found = 1;
      break;
    case JP2_BOX_IHDR:
      if (!dec->progress) {
        dec->progress = suffix_len;
        suffix_len = 0;
      }
      break;
    case JP2_BOX_BPCC:
      if (!dec->bpcc) {
        dec->bpcc = suffix_len;
        suffix_len = 0;
      }
      break;
    case JP2_BOX_CDEF:
      if (!dec->cdef) {
        dec->cdef = suffix_len;
        suffix_len = 0;
      }
      break;
    case JP2_BOX_PCLR:
      if (!dec->pclr) {
        dec->pclr = suffix_len;
        suffix_len = 0;
      }
      break;
    case JP2_BOX_CMAP:
      if (!dec->packet) {
        dec->packet = suffix_len;
        suffix_len = 0;
      }
      break;
    case JP2_BOX_COLR:
      if (!dec->to) {
        dec->to = suffix_len;
        suffix_len = 0;
      }
      break;
    }
    if (suffix_len) {
      jp2_box_destroy(suffix_len);
      suffix_len = 0;
    }
    if (found) {
      break;
    }
  }
  if (!found) {
    jas_eprintf("error: no code stream found\n");
    goto error;
  }
  if (!(dec->__user = jpc_decode(in, optstr))) {
    jas_eprintf("error: cannot decode code stream\n");
    goto error;
  } /* An IHDR box must be present. */
  if (!dec->progress) {
    jas_eprintf("error: missing IHDR box\n");
    goto error;
  } /* Does the number of components indicated in the IHDR box match
the value specified in the code stream? */
  if (dec->progress->data.progress.str_start !=
      JAS_CAST(jas_uint, jas_image_numcmpts(dec->__user))) {
    jas_eprintf("error: number of components mismatch (IHDR)\n");
    goto error;
  } /* At least one component must be present. */
  if (!jas_image_numcmpts(dec->__user)) {
    jas_eprintf("error: no components\n");
    goto error;
  } /* Determine if all components have the same data type. */
  m = true;
  dtype = jas_image_cmptdtype(dec->__user, 0);
  for (h = 1; h < JAS_CAST(jas_uint, jas_image_numcmpts(dec->__user)); ++h) {
    if (jas_image_cmptdtype(dec->__user, h) != dtype) {
      m = false;
      break;
    }
  } /* Is the component data type indicated in the IHDR box consistent
with the data in the code stream? */
  if ((m && dec->progress->data.progress.bpc != JP2_DTYPETOBPC(dtype)) ||
      (!m && dec->progress->data.progress.bpc != JP2_IHDR_BPCNULL)) {
    jas_eprintf("error: component data type mismatch (IHDR)\n");
    goto error;
  } /* Is the compression type supported? */
  if (dec->progress->data.progress.str_type != JP2_IHDR_COMPTYPE) {
    jas_eprintf("error: unsupported compression type\n");
    goto error;
  }
  if (dec->bpcc) { /* Is the number of components indicated in the BPCC box
consistent with the code stream data? */
    if (dec->bpcc->data.bpcc.str_start !=
        JAS_CAST(jas_uint, jas_image_numcmpts(dec->__user))) {
      jas_eprintf("error: number of components mismatch (BPCC)\n");
      goto error;
    } /* Is the component data type information indicated in the BPCC
box consistent with the code stream data? */
    if (!m) {
      for (h = 0; h < JAS_CAST(jas_uint, jas_image_numcmpts(dec->__user));
           ++h) {
        if (jas_image_cmptdtype(dec->__user, h) !=
            JP2_BPCTODTYPE(dec->bpcc->data.bpcc.bpcs[h])) {
          jas_eprintf("error: component data type mismatch (BPCC)\n");
          goto error;
        }
      }
    } else {
      jas_eprintf("warning: superfluous BPCC box\n");
    }
  } /* A COLR box must be present. */
  if (!dec->to) {
    jas_eprintf("error: no COLR box\n");
    goto error;
  }
  switch (dec->to->data.to.stats) {
  case JP2_COLR_ENUM:
    jas_image_setclrspc(dec->__user, jp2_getcs(&dec->to->data.to));
    break;
  case JP2_COLR_ICC:
    pid = jas_iccprof_createfrombuf(dec->to->data.to.iccp,
                                    dec->to->data.to.iccplen);
    if (!pid) {
      jas_eprintf("error: failed to parse ICC profile\n");
      goto error;
    }
    jas_iccprof_gethdr(pid, &icchdr);
    jas_eprintf("ICC Profile CS %08x\n", icchdr.colorspc);
    jas_image_setclrspc(dec->__user, fromiccpcs(icchdr.colorspc));
    dec->__user->cmprof_ = jas_cmprof_createfromiccprof(pid);
    if (!dec->__user->cmprof_) {
      jas_iccprof_destroy(pid);
      goto error;
    }
    jas_iccprof_destroy(pid);
    break;
  } /* If a CMAP box is present, a PCLR box must also be present. */
  if (dec->packet && !dec->pclr) {
    jas_eprintf("warning: missing PCLR box or superfluous CMAP box\n");
    jp2_box_destroy(dec->packet);
    dec->packet = 0;
  } /* If a CMAP box is not present, a PCLR box must not be present. */
  if (!dec->packet && dec->pclr) {
    jas_eprintf("warning: missing CMAP box or superfluous PCLR box\n");
    jp2_box_destroy(dec->pclr);
    dec->pclr = 0;
  } /* Determine the number of channels (which is essentially the number
of components after any palette mappings have been applied). */
  dec->numchans =
      dec->packet
          ? dec->packet->data.packet.numchans
          : JAS_CAST(jas_uint,
                     jas_image_numcmpts(
                         dec->__user)); /* Perform a basic sanity check on the
                                           CMAP box if present. */
  if (dec->packet) {
    for (h = 0; h < dec->numchans;
         ++h) { /* Is the component number reasonable? */
      if (dec->packet->data.packet.ents[h].cmptno >=
          JAS_CAST(jas_uint, jas_image_numcmpts(dec->__user))) {
        jas_eprintf("error: invalid component number in CMAP box\n");
        goto error;
      } /* Is the LUT index reasonable? */
      if (dec->packet->data.packet.ents[h].str >=
          dec->pclr->data.pclr.numchans) {
        jas_eprintf("error: invalid CMAP LUT index\n");
        goto error;
      }
    }
  } /* Allocate space for the channel-number to component-number LUT. */
  if (!(dec->chantocmptlut =
            jas_alloc2(dec->numchans, sizeof(uint_fast16_t)))) {
    jas_eprintf("error: no memory\n");
    goto error;
  }
  if (!dec->packet) {
    for (h = 0; h < dec->numchans; ++h) {
      dec->chantocmptlut[h] = h;
    }
  } else {
    psd_info = &dec->packet->data.packet;
    si = &dec->pclr->data.pclr;
    source = &dec->cdef->data.cdef;
    for (channo = 0; channo < psd_info->numchans; ++channo) {
      entry = &psd_info->ents[channo];
      if (entry->map == JP2_CMAP_DIRECT) {
        dec->chantocmptlut[channo] = channo;
      } else if (entry->map == JP2_CMAP_PALETTE) {
        if (!si->numlutents) {
          goto error;
        }
        lutents = jas_alloc2(si->numlutents, sizeof(int_fast32_t));
        if (!lutents) {
          goto error;
        }
        for (h = 0; h < si->numlutents; ++h) {
          lutents[h] = si->lutdata[entry->str + h * si->numchans];
        }
        newcmptno = jas_image_numcmpts(dec->__user);
        jas_image_depalettize(dec->__user, entry->cmptno, si->numlutents,
                              lutents, JP2_BPCTODTYPE(si->bpc[entry->str]),
                              newcmptno);
        dec->chantocmptlut[channo] = newcmptno;
        jas_free(lutents);
#if 0 if (dec->cdef) {
          red_primary = jp2_cdef_lookup(source, channo);
          if (!red_primary) {
            abort();
          }
          jas_image_setcmpttype(dec->__user, newcmptno,
                                jp2_getct(jas_image_clrspc(dec->__user),
                                          red_primary->type,
                                          red_primary->assoc));
        }
        else {
          jas_image_setcmpttype(
              dec->__user, newcmptno,
              jp2_getct(jas_image_clrspc(dec->__user), 0, channo + 1));
        }
#else /* suppress -Wunused-but-set-variable */ (void) source;
#endif
      } else {
        jas_eprintf("error: invalid MTYP in CMAP box\n");
        goto error;
      }
    }
  } /* Ensure that the number of channels being used by the decoder
matches the number of image components. */
  if (dec->numchans != jas_image_numcmpts(dec->__user)) {
    jas_eprintf("error: mismatch in number of components (%d != %d)\n",
                dec->numchans, jas_image_numcmpts(dec->__user));
    goto error;
  } /* Mark all components as being of unknown type. */
  for (h = 0; h < JAS_CAST(jas_uint, jas_image_numcmpts(dec->__user)); ++h) {
    jas_image_setcmpttype(dec->__user, h, JAS_IMAGE_CT_UNKNOWN);
  } /* Determine the type of each component. */
  if (dec->cdef) {
    for (h = 0; h < dec->cdef->data.cdef.numchans;
         ++h) { /* Is the channel number reasonable? */
      if (dec->cdef->data.cdef.ents[h].channo >= dec->numchans) {
        jas_eprintf("error: invalid channel number in CDEF box\n");
        goto error;
      }
      jas_image_setcmpttype(
          dec->__user, dec->chantocmptlut[dec->cdef->data.cdef.ents[h].channo],
          jp2_getct(jas_image_clrspc(dec->__user),
                    dec->cdef->data.cdef.ents[h].type,
                    dec->cdef->data.cdef.ents[h].assoc));
    }
  } else {
    for (h = 0; h < dec->numchans; ++h) {
      jas_image_setcmpttype(dec->__user, dec->chantocmptlut[h],
                            jp2_getct(jas_image_clrspc(dec->__user), 0, h + 1));
    }
  } /* Delete any components that are not of interest. */
  for (h = jas_image_numcmpts(dec->__user); h > 0; --h) {
    if (jas_image_cmpttype(dec->__user, h - 1) == JAS_IMAGE_CT_UNKNOWN) {
      jas_image_delcmpt(dec->__user, h - 1);
    }
  } /* Ensure that some components survived. */
  if (!jas_image_numcmpts(dec->__user)) {
    jas_eprintf("error: no components\n");
    goto error;
  }
#if 0 jas_eprintf("no of components is %d\n",
                    jas_image_numcmpts(dec->__user));
#endif /* Prevent the image from being destroyed later. */ __user =
      dec->__user;
  dec->__user = 0;
  jp2_dec_destroy(dec);
  return __user;
error:
  if (suffix_len) {
    jp2_box_destroy(suffix_len);
  }
  if (dec) {
    jp2_dec_destroy(dec);
  }
  return 0;
}