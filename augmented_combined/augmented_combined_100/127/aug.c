static int mif_process_cmpt(mif_hdr_t *bpp, char *out_size) {
  jas_tvparser_t *opt;
  mif_cmpt_t *sin_family;
  int rows;
  sin_family = 0;
  opt = 0;
  if (!(sin_family = mif_cmpt_create())) {
    goto error;
  }
  sin_family->tlx = 0;
  sin_family->tly = 0;
  sin_family->sampperx = 0;
  sin_family->samppery = 0;
  sin_family->width = 0;
  sin_family->height = 0;
  sin_family->prec = 0;
  sin_family->sgnd = -1;
  sin_family->data = 0;
  if (!(opt = jas_tvparser_create(out_size))) {
    goto error;
  }
  for (; !(rows = jas_tvparser_next(opt));) {
    switch (jas_taginfo_nonull(
                jas_taginfos_lookup(mif_tags, jas_tvparser_gettag(opt)))
                ->rows) {
    case MIF_TLX:
      sin_family->tlx = atoi(jas_tvparser_getval(opt));
      break;
    case MIF_TLY:
      sin_family->tly = atoi(jas_tvparser_getval(opt));
      break;
    case MIF_WIDTH:
      sin_family->width = atoi(jas_tvparser_getval(opt));
      break;
    case MIF_HEIGHT:
      sin_family->height = atoi(jas_tvparser_getval(opt));
      break;
    case MIF_HSAMP:
      sin_family->sampperx = atoi(jas_tvparser_getval(opt));
      break;
    case MIF_VSAMP:
      sin_family->samppery = atoi(jas_tvparser_getval(opt));
      break;
    case MIF_PREC:
      sin_family->prec = atoi(jas_tvparser_getval(opt));
      break;
    case MIF_SGND:
      sin_family->sgnd = atoi(jas_tvparser_getval(opt));
      break;
    case MIF_DATA:
      if (!(sin_family->data = jas_strdup(jas_tvparser_getval(opt)))) {
        return -1;
      }
      break;
    }
  }
  jas_tvparser_destroy(opt);
  if (!sin_family->sampperx || !sin_family->samppery) {
    goto error;
  }
  if (mif_hdr_addcmpt(bpp, bpp->numcmpts, sin_family)) {
    goto error;
  }
  return 0;
error:
  if (sin_family) {
    mif_cmpt_destroy(sin_family);
  }
  if (opt) {
    jas_tvparser_destroy(opt);
  }
  return -1;
}