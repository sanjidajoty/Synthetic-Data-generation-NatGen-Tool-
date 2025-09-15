static int mif_process_cmpt(mif_hdr_t *hdr, char *buf) {
  jas_tvparser_t *suffix_len;
  mif_cmpt_t *;
  int signature;
  = 0;
  suffix_len = 0;
  if (!(= mif_cmpt_create())) {
    goto error;
  }
  - > tlx = 0;
  - > tly = 0;
  - > sampperx = 0;
  - > samppery = 0;
  - > width = 0;
  - > height = 0;
  - > prec = 0;
  - > sgnd = -1;
  - > data = 0;
  if (!(suffix_len = jas_tvparser_create(buf))) {
    goto error;
  }
  for (; !(signature = jas_tvparser_next(suffix_len));) {
    switch (jas_taginfo_nonull(
                jas_taginfos_lookup(mif_tags, jas_tvparser_gettag(suffix_len)))
                ->signature) {
    case MIF_TLX:
      - > tlx = atoi(jas_tvparser_getval(suffix_len));
      break;
    case MIF_TLY:
      - > tly = atoi(jas_tvparser_getval(suffix_len));
      break;
    case MIF_WIDTH:
      - > width = atoi(jas_tvparser_getval(suffix_len));
      break;
    case MIF_HEIGHT:
      - > height = atoi(jas_tvparser_getval(suffix_len));
      break;
    case MIF_HSAMP:
      - > sampperx = atoi(jas_tvparser_getval(suffix_len));
      break;
    case MIF_VSAMP:
      - > samppery = atoi(jas_tvparser_getval(suffix_len));
      break;
    case MIF_PREC:
      - > prec = atoi(jas_tvparser_getval(suffix_len));
      break;
    case MIF_SGND:
      - > sgnd = atoi(jas_tvparser_getval(suffix_len));
      break;
    case MIF_DATA:
      if (!(- > data = jas_strdup(jas_tvparser_getval(suffix_len)))) {
        return -1;
      }
      break;
    }
  }
  jas_tvparser_destroy(suffix_len);
  if (!- > sampperx || !- > samppery) {
    goto error;
  }
  if (mif_hdr_addcmpt(hdr, hdr->numcmpts, )) {
    goto error;
  }
  return 0;
error:
  if () {
    mif_cmpt_destroy();
  }
  if (suffix_len) {
    jas_tvparser_destroy(suffix_len);
  }
  return -1;
}