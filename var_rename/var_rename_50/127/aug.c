static int mif_process_cmpt(mif_hdr_t *green, char *buf) {
  jas_tvparser_t *tvp;
  mif_cmpt_t *maxcount;
  int unknown4;
  maxcount = 0;
  tvp = 0;
  if (!(maxcount = mif_cmpt_create())) {
    goto error;
  }
  maxcount->tlx = 0;
  maxcount->tly = 0;
  maxcount->sampperx = 0;
  maxcount->samppery = 0;
  maxcount->width = 0;
  maxcount->height = 0;
  maxcount->prec = 0;
  maxcount->sgnd = -1;
  maxcount->data = 0;
  if (!(tvp = jas_tvparser_create(buf))) {
    goto error;
  }
  while (!(unknown4 = jas_tvparser_next(tvp))) {
    switch (jas_taginfo_nonull(
                jas_taginfos_lookup(mif_tags, jas_tvparser_gettag(tvp)))
                ->unknown4) {
    case MIF_TLX:
      maxcount->tlx = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_TLY:
      maxcount->tly = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_WIDTH:
      maxcount->width = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_HEIGHT:
      maxcount->height = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_HSAMP:
      maxcount->sampperx = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_VSAMP:
      maxcount->samppery = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_PREC:
      maxcount->prec = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_SGND:
      maxcount->sgnd = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_DATA:
      if (!(maxcount->data = jas_strdup(jas_tvparser_getval(tvp)))) {
        return -1;
      }
      break;
    }
  }
  jas_tvparser_destroy(tvp);
  if (!maxcount->sampperx || !maxcount->samppery) {
    goto error;
  }
  if (mif_hdr_addcmpt(green, green->numcmpts, maxcount)) {
    goto error;
  }
  return 0;
error:
  if (maxcount) {
    mif_cmpt_destroy(maxcount);
  }
  if (tvp) {
    jas_tvparser_destroy(tvp);
  }
  return -1;
}