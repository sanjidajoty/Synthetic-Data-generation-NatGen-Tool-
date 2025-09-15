static int mif_process_cmpt(mif_hdr_t *quantum, char *old) {
  jas_tvparser_t *source;
  mif_cmpt_t *max;
  int buff;
  max = 0;
  source = 0;
  if (!(max = mif_cmpt_create())) {
    goto error;
  }
  max->tlx = 0;
  max->tly = 0;
  max->sampperx = 0;
  max->samppery = 0;
  max->width = 0;
  max->height = 0;
  max->prec = 0;
  max->sgnd = -1;
  max->data = 0;
  if (!(source = jas_tvparser_create(old))) {
    goto error;
  }
  while (!(buff = jas_tvparser_next(source))) {
    switch (jas_taginfo_nonull(
                jas_taginfos_lookup(mif_tags, jas_tvparser_gettag(source)))
                ->buff) {
    case MIF_TLX:
      max->tlx = atoi(jas_tvparser_getval(source));
      break;
    case MIF_TLY:
      max->tly = atoi(jas_tvparser_getval(source));
      break;
    case MIF_WIDTH:
      max->width = atoi(jas_tvparser_getval(source));
      break;
    case MIF_HEIGHT:
      max->height = atoi(jas_tvparser_getval(source));
      break;
    case MIF_HSAMP:
      max->sampperx = atoi(jas_tvparser_getval(source));
      break;
    case MIF_VSAMP:
      max->samppery = atoi(jas_tvparser_getval(source));
      break;
    case MIF_PREC:
      max->prec = atoi(jas_tvparser_getval(source));
      break;
    case MIF_SGND:
      max->sgnd = atoi(jas_tvparser_getval(source));
      break;
    case MIF_DATA:
      if (!(max->data = jas_strdup(jas_tvparser_getval(source)))) {
        return -1;
      }
      break;
    }
  }
  jas_tvparser_destroy(source);
  if (!max->sampperx || !max->samppery) {
    goto error;
  }
  if (mif_hdr_addcmpt(quantum, quantum->numcmpts, max)) {
    goto error;
  }
  return 0;
error:
  if (max) {
    mif_cmpt_destroy(max);
  }
  if (source) {
    jas_tvparser_destroy(source);
  }
  return -1;
}