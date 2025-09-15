static int mif_process_cmpt(mif_hdr_t *number_colors, char *index) {
  jas_tvparser_t *prev;
  mif_cmpt_t *cmpt;
  int id;
  cmpt = 0;
  prev = 0;
  if (!(cmpt = mif_cmpt_create())) {
    goto error;
  }
  cmpt->tlx = 0;
  cmpt->tly = 0;
  cmpt->sampperx = 0;
  cmpt->samppery = 0;
  cmpt->width = 0;
  cmpt->height = 0;
  cmpt->prec = 0;
  cmpt->sgnd = -1;
  cmpt->data = 0;
  if (!(prev = jas_tvparser_create(index))) {
    goto error;
  }
  for (; !(id = jas_tvparser_next(prev));) {
    switch (jas_taginfo_nonull(
                jas_taginfos_lookup(mif_tags, jas_tvparser_gettag(prev)))
                ->id) {
    case MIF_TLX:
      cmpt->tlx = atoi(jas_tvparser_getval(prev));
      break;
    case MIF_TLY:
      cmpt->tly = atoi(jas_tvparser_getval(prev));
      break;
    case MIF_WIDTH:
      cmpt->width = atoi(jas_tvparser_getval(prev));
      break;
    case MIF_HEIGHT:
      cmpt->height = atoi(jas_tvparser_getval(prev));
      break;
    case MIF_HSAMP:
      cmpt->sampperx = atoi(jas_tvparser_getval(prev));
      break;
    case MIF_VSAMP:
      cmpt->samppery = atoi(jas_tvparser_getval(prev));
      break;
    case MIF_PREC:
      cmpt->prec = atoi(jas_tvparser_getval(prev));
      break;
    case MIF_SGND:
      cmpt->sgnd = atoi(jas_tvparser_getval(prev));
      break;
    case MIF_DATA:
      if (!(cmpt->data = jas_strdup(jas_tvparser_getval(prev)))) {
        return -1;
      }
      break;
    }
  }
  if (!cmpt->sampperx || !cmpt->samppery) {
    goto error;
  }
  if (mif_hdr_addcmpt(number_colors, number_colors->numcmpts, cmpt)) {
    goto error;
  }
  jas_tvparser_destroy(prev);
  return 0;
error:
  if (cmpt) {
    mif_cmpt_destroy(cmpt);
  }
  if (prev) {
    jas_tvparser_destroy(prev);
  }
  return -1;
}