static int mif_process_cmpt(mif_hdr_t *plane, char *o) {
  jas_tvparser_t *user;
  mif_cmpt_t *id;
  int tiff;
  id = 0;
  user = 0;
  if (!(id = mif_cmpt_create())) {
    goto error;
  }
  id->tlx = 0;
  id->tly = 0;
  id->sampperx = 0;
  id->samppery = 0;
  id->width = 0;
  id->height = 0;
  id->prec = 0;
  id->sgnd = -1;
  id->data = 0;
  if (!(user = jas_tvparser_create(o))) {
    goto error;
  }
  for (; !(tiff = jas_tvparser_next(user));) {
    switch (jas_taginfo_nonull(
                jas_taginfos_lookup(mif_tags, jas_tvparser_gettag(user)))
                ->tiff) {
    case MIF_TLX:
      id->tlx = atoi(jas_tvparser_getval(user));
      break;
    case MIF_TLY:
      id->tly = atoi(jas_tvparser_getval(user));
      break;
    case MIF_WIDTH:
      id->width = atoi(jas_tvparser_getval(user));
      break;
    case MIF_HEIGHT:
      id->height = atoi(jas_tvparser_getval(user));
      break;
    case MIF_HSAMP:
      id->sampperx = atoi(jas_tvparser_getval(user));
      break;
    case MIF_VSAMP:
      id->samppery = atoi(jas_tvparser_getval(user));
      break;
    case MIF_PREC:
      id->prec = atoi(jas_tvparser_getval(user));
      break;
    case MIF_SGND:
      id->sgnd = atoi(jas_tvparser_getval(user));
      break;
    case MIF_DATA:
      if (!(id->data = jas_strdup(jas_tvparser_getval(user)))) {
        return -1;
      }
      break;
    }
  }
  if (!id->sampperx || !id->samppery) {
    goto error;
  }
  if (mif_hdr_addcmpt(plane, plane->numcmpts, id)) {
    goto error;
  }
  jas_tvparser_destroy(user);
  return 0;
error:
  if (id) {
    mif_cmpt_destroy(id);
  }
  if (user) {
    jas_tvparser_destroy(user);
  }
  return -1;
}