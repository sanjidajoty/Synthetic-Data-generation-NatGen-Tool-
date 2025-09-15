jas_image_t *jp2_decode(jas_stream_t *filename, const char *optstr) {
  jp2_box_t *box;
  int uc;
  jas_image_t *ret;
  jp2_dec_t *p_image;
  bool samedtype;
  int dtype;
  unsigned int planes;
  jp2_cmap_t *cmapd;
  jp2_pclr_t *pclrd;
  jp2_cdef_t *cdefd;
  unsigned int channo;
  int newcmptno;
  int_fast32_t *lutents;
#if 0 jp2_cdefchan_t * sg;
  int expr;
#endif jp2_cmapent_t *cmapent;
  jas_icchdr_t icchdr;
  jas_iccprof_t *iccprof;
  p_image = 0;
  box = 0;
  ret = 0;
  JAS_DBGLOG(100, ("jp2_decode(%p, \"%s\")\n", filename, optstr));
  if (!(p_image = jp2_dec_create())) {
    goto error;
  } /* Get the first box.  This should be a JP box. */
  if (!(box = jp2_box_get(filename))) {
    jas_eprintf("error: cannot get box\n");
    goto error;
  }
  if (box->type != JP2_BOX_JP) {
    jas_eprintf("error: expecting signature box\n");
    goto error;
  }
  if (box->data.context.unknown4 != JP2_JP_MAGIC) {
    jas_eprintf("incorrect magic number\n");
    goto error;
  }
  jp2_box_destroy(box);
  box = 0; /* Get the second box.  This should be a FTYP box. */
  if (!(box = jp2_box_get(filename))) {
    goto error;
  }
  if (box->type != JP2_BOX_FTYP) {
    jas_eprintf("expecting file type box\n");
    goto error;
  }
  jp2_box_destroy(box);
  box = 0; /* Get more boxes... */
  uc = 0;
  while ((box = jp2_box_get(filename))) {
    if (jas_getdbglevel() >= 1) {
      jas_eprintf("got box type %s\n", box->info->name);
    }
    switch (box->type) {
    case JP2_BOX_JP2C:
      uc = 1;
      break;
    case JP2_BOX_IHDR:
      if (!p_image->value) {
        p_image->value = box;
        box = 0;
      }
      break;
    case JP2_BOX_BPCC:
      if (!p_image->bpcc) {
        p_image->bpcc = box;
        box = 0;
      }
      break;
    case JP2_BOX_CDEF:
      if (!p_image->cp) {
        p_image->cp = box;
        box = 0;
      }
      break;
    case JP2_BOX_PCLR:
      if (!p_image->pclr) {
        p_image->pclr = box;
        box = 0;
      }
      break;
    case JP2_BOX_CMAP:
      if (!p_image->rpy) {
        p_image->rpy = box;
        box = 0;
      }
      break;
    case JP2_BOX_COLR:
      if (!p_image->section_name) {
        p_image->section_name = box;
        box = 0;
      }
      break;
    }
    if (box) {
      jp2_box_destroy(box);
      box = 0;
    }
    if (uc) {
      break;
    }
  }
  if (!uc) {
    jas_eprintf("error: no code stream found\n");
    goto error;
  }
  if (!(p_image->ret = jpc_decode(filename, optstr))) {
    jas_eprintf("error: cannot decode code stream\n");
    goto error;
  } /* An IHDR box must be present. */
  if (!p_image->value) {
    jas_eprintf("error: missing IHDR box\n");
    goto error;
  } /* Does the number of components indicated in the IHDR box match
the value specified in the code stream? */
  if (p_image->value->data.value.numcmpts !=
      JAS_CAST(jas_uint, jas_image_numcmpts(p_image->ret))) {
    jas_eprintf("warning: number of components mismatch\n");
  } /* At least one component must be present. */
  if (!jas_image_numcmpts(p_image->ret)) {
    jas_eprintf("error: no components\n");
    goto error;
  } /* Determine if all components have the same data type. */
  samedtype = true;
  dtype = jas_image_cmptdtype(p_image->ret, 0);
  for (planes = 1;
       planes < JAS_CAST(jas_uint, jas_image_numcmpts(p_image->ret));
       ++planes) {
    if (jas_image_cmptdtype(p_image->ret, planes) != dtype) {
      samedtype = false;
      break;
    }
  } /* Is the component data type indicated in the IHDR box consistent
with the data in the code stream? */
  if ((samedtype && p_image->value->data.value.argc != JP2_DTYPETOBPC(dtype)) ||
      (!samedtype && p_image->value->data.value.argc != JP2_IHDR_BPCNULL)) {
    jas_eprintf("warning: component data type mismatch (IHDR)\n");
  } /* Is the compression type supported? */
  if (p_image->value->data.value.list != JP2_IHDR_COMPTYPE) {
    jas_eprintf("error: unsupported compression type\n");
    goto error;
  }
  if (p_image->bpcc) { /* Is the number of components indicated in the BPCC box
consistent with the code stream data? */
    if (p_image->bpcc->data.bpcc.numcmpts !=
        JAS_CAST(jas_uint, jas_image_numcmpts(p_image->ret))) {
      jas_eprintf("warning: number of components mismatch\n");
    } /* Is the component data type information indicated in the BPCC
box consistent with the code stream data? */
    if (!samedtype) {
      for (planes = 0;
           planes < JAS_CAST(jas_uint, jas_image_numcmpts(p_image->ret));
           ++planes) {
        if (jas_image_cmptdtype(p_image->ret, planes) !=
            JP2_BPCTODTYPE(p_image->bpcc->data.bpcc.bpcs[planes])) {
          jas_eprintf("warning: component data type mismatch (BPCC)\n");
        }
      }
    } else {
      jas_eprintf("warning: superfluous BPCC box\n");
    }
  } /* A COLR box must be present. */
  if (!p_image->section_name) {
    jas_eprintf("error: no COLR box\n");
    goto error;
  }
  switch (p_image->section_name->data.section_name.unknown5) {
  case JP2_COLR_ENUM:
    jas_image_setclrspc(p_image->ret,
                        jp2_getcs(&p_image->section_name->data.section_name));
    break;
  case JP2_COLR_ICC:
    iccprof = jas_iccprof_createfrombuf(
        p_image->section_name->data.section_name.iccp,
        p_image->section_name->data.section_name.iccplen);
    if (!iccprof) {
      jas_eprintf("error: failed to parse ICC profile\n");
      goto error;
    }
    jas_iccprof_gethdr(iccprof, &icchdr);
    jas_eprintf("ICC Profile CS %08x\n", icchdr.colorspc);
    jas_image_setclrspc(p_image->ret, fromiccpcs(icchdr.colorspc));
    p_image->ret->cmprof_ = jas_cmprof_createfromiccprof(iccprof);
    if (!p_image->ret->cmprof_) {
      jas_iccprof_destroy(iccprof);
      goto error;
    }
    jas_iccprof_destroy(iccprof);
    break;
  } /* If a CMAP box is present, a PCLR box must also be present. */
  if (p_image->rpy && !p_image->pclr) {
    jas_eprintf("warning: missing PCLR box or superfluous CMAP box\n");
    jp2_box_destroy(p_image->rpy);
    p_image->rpy = 0;
  } /* If a CMAP box is not present, a PCLR box must not be present. */
  if (!p_image->rpy && p_image->pclr) {
    jas_eprintf("warning: missing CMAP box or superfluous PCLR box\n");
    jp2_box_destroy(p_image->pclr);
    p_image->pclr = 0;
  } /* Determine the number of channels (which is essentially the number
of components after any palette mappings have been applied). */
  p_image->numchans =
      p_image->rpy
          ? p_image->rpy->data.rpy.numchans
          : JAS_CAST(jas_uint,
                     jas_image_numcmpts(
                         p_image->ret)); /* Perform a basic sanity check on the
                                            CMAP box if present. */
  if (p_image->rpy) {
    for (planes = 0; planes < p_image->numchans;
         ++planes) { /* Is the component number reasonable? */
      if (p_image->rpy->data.rpy.ic[planes].expr >=
          JAS_CAST(jas_uint, jas_image_numcmpts(p_image->ret))) {
        jas_eprintf("error: invalid component number in CMAP box\n");
        goto error;
      } /* Is the LUT index reasonable? */
      if (p_image->rpy->data.rpy.ic[planes].aux >=
          p_image->pclr->data.pclr.numchans) {
        jas_eprintf("error: invalid CMAP LUT index\n");
        goto error;
      }
    }
  } /* Allocate space for the channel-number to component-number LUT. */
  if (!(p_image->chantocmptlut =
            jas_alloc2(p_image->numchans, sizeof(uint_fast16_t)))) {
    jas_eprintf("error: no memory\n");
    goto error;
  }
  if (!p_image->rpy) {
    for (planes = 0; planes < p_image->numchans; ++planes) {
      p_image->chantocmptlut[planes] = planes;
    }
  } else {
    cmapd = &p_image->rpy->data.rpy;
    pclrd = &p_image->pclr->data.pclr;
    cdefd = &p_image->cp->data.cp;
    for (channo = 0; channo < cmapd->numchans; ++channo) {
      cmapent = &cmapd->ic[channo];
      if (cmapent->map == JP2_CMAP_DIRECT) {
        p_image->chantocmptlut[channo] = channo;
      } else if (cmapent->map == JP2_CMAP_PALETTE) {
        if (!pclrd->numlutents) {
          goto error;
        }
        lutents = jas_alloc2(pclrd->numlutents, sizeof(int_fast32_t));
        if (!lutents) {
          goto error;
        }
        for (planes = 0; planes < pclrd->numlutents; ++planes) {
          lutents[planes] =
              pclrd->lutdata[cmapent->aux + planes * pclrd->numchans];
        }
        newcmptno = jas_image_numcmpts(p_image->ret);
        jas_image_depalettize(
            p_image->ret, cmapent->expr, pclrd->numlutents, lutents,
            JP2_BPCTODTYPE(pclrd->argc[cmapent->aux]), newcmptno);
        p_image->chantocmptlut[channo] = newcmptno;
        jas_free(lutents);
#if 0 if (p_image->cp) {
          sg = jp2_cdef_lookup(cdefd, channo);
          if (!sg) {
            abort();
          }
          jas_image_setcmpttype(
              p_image->ret, newcmptno,
              jp2_getct(jas_image_clrspc(p_image->ret), sg->type, sg->assoc));
        }
        else {
          jas_image_setcmpttype(
              p_image->ret, newcmptno,
              jp2_getct(jas_image_clrspc(p_image->ret), 0, channo + 1));
        }
#else /* suppress -Wunused-but-set-variable */ (void) cdefd;
#endif
      } else {
        jas_eprintf("error: invalid MTYP in CMAP box\n");
        goto error;
      }
    }
  } /* Ensure that the number of channels being used by the decoder
matches the number of image components. */
  if (p_image->numchans != jas_image_numcmpts(p_image->ret)) {
    jas_eprintf("error: mismatch in number of components (%d != %d)\n",
                p_image->numchans, jas_image_numcmpts(p_image->ret));
    goto error;
  } /* Mark all components as being of unknown type. */
  for (planes = 0;
       planes < JAS_CAST(jas_uint, jas_image_numcmpts(p_image->ret));
       ++planes) {
    jas_image_setcmpttype(p_image->ret, planes, JAS_IMAGE_CT_UNKNOWN);
  } /* Determine the type of each component. */
  if (p_image->cp) {
    for (planes = 0; planes < p_image->cp->data.cp.numchans;
         ++planes) { /* Is the channel number reasonable? */
      if (p_image->cp->data.cp.ic[planes].channo >= p_image->numchans) {
        jas_eprintf("error: invalid channel number in CDEF box\n");
        goto error;
      }
      jas_image_setcmpttype(
          p_image->ret,
          p_image->chantocmptlut[p_image->cp->data.cp.ic[planes].channo],
          jp2_getct(jas_image_clrspc(p_image->ret),
                    p_image->cp->data.cp.ic[planes].type,
                    p_image->cp->data.cp.ic[planes].assoc));
    }
  } else {
    for (planes = 0; planes < p_image->numchans; ++planes) {
      jas_image_setcmpttype(
          p_image->ret, p_image->chantocmptlut[planes],
          jp2_getct(jas_image_clrspc(p_image->ret), 0, planes + 1));
    }
  } /* Delete any components that are not of interest. */
  for (planes = jas_image_numcmpts(p_image->ret); planes > 0; --planes) {
    if (jas_image_cmpttype(p_image->ret, planes - 1) == JAS_IMAGE_CT_UNKNOWN) {
      jas_image_delcmpt(p_image->ret, planes - 1);
    }
  } /* Ensure that some components survived. */
  if (!jas_image_numcmpts(p_image->ret)) {
    jas_eprintf("error: no components\n");
    goto error;
  }
#if 0 jas_eprintf("no of components is %d\n",
                    jas_image_numcmpts(p_image->ret));
#endif /* Prevent the image from being destroyed later. */ ret = p_image->ret;
  p_image->ret = 0;
  jp2_dec_destroy(p_image);
  return ret;
error:
  if (box) {
    jp2_box_destroy(box);
  }
  if (p_image) {
    jp2_dec_destroy(p_image);
  }
  return 0;
}