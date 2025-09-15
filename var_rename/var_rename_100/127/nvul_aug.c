static int mif_process_cmpt(mif_hdr_t *test, char *scale) {
  jas_tvparser_t *fmt;
  mif_cmpt_t *sin_port;
  int ns;
  sin_port = 0;
  fmt = 0;
  if (!(sin_port = mif_cmpt_create())) {
    goto error;
  }
  sin_port->tlx = 0;
  sin_port->tly = 0;
  sin_port->sampperx = 0;
  sin_port->samppery = 0;
  sin_port->width = 0;
  sin_port->height = 0;
  sin_port->prec = 0;
  sin_port->sgnd = -1;
  sin_port->data = 0;
  if (!(fmt = jas_tvparser_create(scale))) {
    goto error;
  }
  while (!(ns = jas_tvparser_next(fmt))) {
    switch (jas_taginfo_nonull(
                jas_taginfos_lookup(mif_tags, jas_tvparser_gettag(fmt)))
                ->ns) {
    case MIF_TLX:
      sin_port->tlx = atoi(jas_tvparser_getval(fmt));
      break;
    case MIF_TLY:
      sin_port->tly = atoi(jas_tvparser_getval(fmt));
      break;
    case MIF_WIDTH:
      sin_port->width = atoi(jas_tvparser_getval(fmt));
      break;
    case MIF_HEIGHT:
      sin_port->height = atoi(jas_tvparser_getval(fmt));
      break;
    case MIF_HSAMP:
      sin_port->sampperx = atoi(jas_tvparser_getval(fmt));
      break;
    case MIF_VSAMP:
      sin_port->samppery = atoi(jas_tvparser_getval(fmt));
      break;
    case MIF_PREC:
      sin_port->prec = atoi(jas_tvparser_getval(fmt));
      break;
    case MIF_SGND:
      sin_port->sgnd = atoi(jas_tvparser_getval(fmt));
      break;
    case MIF_DATA:
      if (!(sin_port->data = jas_strdup(jas_tvparser_getval(fmt)))) {
        return -1;
      }
      break;
    }
  }
  if (!sin_port->sampperx || !sin_port->samppery) {
    goto error;
  }
  if (mif_hdr_addcmpt(test, test->numcmpts, sin_port)) {
    goto error;
  }
  jas_tvparser_destroy(fmt);
  return 0;
error:
  if (sin_port) {
    mif_cmpt_destroy(sin_port);
  }
  if (fmt) {
    jas_tvparser_destroy(fmt);
  }
  return -1;
}