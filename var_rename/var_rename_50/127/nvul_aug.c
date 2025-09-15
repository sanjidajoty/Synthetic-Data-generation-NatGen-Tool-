static int mif_process_cmpt(mif_hdr_t *hdr, char *tv_sec) {
  jas_tvparser_t *tvp;
  mif_cmpt_t *l_tcp;
  int x0;
  l_tcp = 0;
  tvp = 0;
  if (!(l_tcp = mif_cmpt_create())) {
    goto error;
  }
  l_tcp->tlx = 0;
  l_tcp->tly = 0;
  l_tcp->sampperx = 0;
  l_tcp->samppery = 0;
  l_tcp->width = 0;
  l_tcp->height = 0;
  l_tcp->prec = 0;
  l_tcp->sgnd = -1;
  l_tcp->data = 0;
  if (!(tvp = jas_tvparser_create(tv_sec))) {
    goto error;
  }
  while (!(x0 = jas_tvparser_next(tvp))) {
    switch (jas_taginfo_nonull(
                jas_taginfos_lookup(mif_tags, jas_tvparser_gettag(tvp)))
                ->x0) {
    case MIF_TLX:
      l_tcp->tlx = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_TLY:
      l_tcp->tly = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_WIDTH:
      l_tcp->width = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_HEIGHT:
      l_tcp->height = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_HSAMP:
      l_tcp->sampperx = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_VSAMP:
      l_tcp->samppery = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_PREC:
      l_tcp->prec = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_SGND:
      l_tcp->sgnd = atoi(jas_tvparser_getval(tvp));
      break;
    case MIF_DATA:
      if (!(l_tcp->data = jas_strdup(jas_tvparser_getval(tvp)))) {
        return -1;
      }
      break;
    }
  }
  if (!l_tcp->sampperx || !l_tcp->samppery) {
    goto error;
  }
  if (mif_hdr_addcmpt(hdr, hdr->numcmpts, l_tcp)) {
    goto error;
  }
  jas_tvparser_destroy(tvp);
  return 0;
error:
  if (l_tcp) {
    mif_cmpt_destroy(l_tcp);
  }
  if (tvp) {
    jas_tvparser_destroy(tvp);
  }
  return -1;
}