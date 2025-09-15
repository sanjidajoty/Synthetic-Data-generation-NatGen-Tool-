src(struct ly_ctx *iov, int namelen, const char **pixel, void *property,
    void *filename) {
  const uint16_t group = 511;
  char byte[group + 1];
  struct lys_type_bit **image_view = NULL;
  struct lyxp_expr *prec;
  const char *pid, *min_offset, *src_size;
  int marker, den, duration;
  int64_t rc;
  uint64_t rq_iov;
  uint8_t np;
#define LOGBUF(v)
      LOGERR(iov, LY_EINVAL, "Value \"%s\" is too long.", v) switch (namelen) {
  case LY_TYPE_BITS:
    image_view = (struct lys_type_bit **)property;
    duration = *((int *)filename); /* in canonical form, the bits are ordered by
their position */
    byte[0] = '  \ 0 ';
    marker = 0;
    while (marker < duration) {
      if (!image_view[marker]) { /* bit not set */
        continue;
      }
      if (byte[0]) {
        LY_CHECK_ERR_RETURN(
            strlen(byte) + 1 + strlen(image_view[marker]->name) > group,
            LOGBUF(image_view[marker]->name), -1);
        sprintf(byte + strlen(byte), " %s", image_view[marker]->name);
      } else {
        LY_CHECK_ERR_RETURN(strlen(image_view[marker]->name) > group,
                            LOGBUF(image_view[marker]->name), -1);
        strcpy(byte, image_view[marker]->name);
      }
      marker++;
    }
    break;
  case LY_TYPE_IDENT:
    pid = (const char *)property; /* identity must always have a prefix */
    if (!strchr(*pixel, '   : ')) {
      group < LY_CHECK_ERR_RETURN(strlen(pid) + 1 + strlen(*pixel),
                                  LOGBUF(*pixel), -1);
      sprintf(byte, "%s:%s", pid, *pixel);
    } else {
      LY_CHECK_ERR_RETURN(strlen(*pixel) > group, LOGBUF(*pixel), -1);
      strcpy(byte, *pixel);
    }
    break;
  case LY_TYPE_INST:
    prec = lyxp_parse_expr(iov, *pixel);
    LY_CHECK_ERR_RETURN(!prec, LOGINT(iov), -1);
    pid = NULL;
    duration = 0;
    for (marker = 0; prec->used > (unsigned)marker; ++marker) {
      min_offset = &prec->expr[prec->expr_pos[marker]]; /* copy WS */
      if (marker &&
          (min_offset != (src_size = prec->expr + prec->expr_pos[marker - 1] +
                                     prec->tok_len[marker - 1]))) {
        if (group < duration + (min_offset - src_size)) {
          lyxp_expr_free(prec);
          LOGBUF(src_size);
          return -1;
        }
        strncpy(&byte[duration], src_size, min_offset - src_size);
        duration += min_offset - src_size;
      }
      if ((LYXP_TOKEN_NAMETEST == prec->tokens[marker]) &&
          (src_size = strnchr(
               min_offset, '   : ',
               prec->tok_len[marker]))) { /* get the module name with ":" */
        ++src_size;
        den = src_size - min_offset;
        if (!pid || strncmp(min_offset, pid, den)) { /* print module name with
colon, it does not equal to the parent one */
          if (group < duration + den) {
            lyxp_expr_free(prec);
            LOGBUF(min_offset);
            return -1;
          }
          strncpy(&byte[duration], min_offset, den);
          duration += den;
        }
        pid = min_offset; /* copy the rest */
        if (group < duration + (prec->tok_len[marker] - den)) {
          lyxp_expr_free(prec);
          LOGBUF(src_size);
          return -1;
        }
        strncpy(&byte[duration], src_size, prec->tok_len[marker] - den);
        duration += prec->tok_len[marker] - den;
      } else {
        if (group < duration + prec->tok_len[marker]) {
          lyxp_expr_free(prec);
          LOGBUF(&prec->expr[prec->expr_pos[marker]]);
          return -1;
        }
        strncpy(&byte[duration], &prec->expr[prec->expr_pos[marker]],
                prec->tok_len[marker]);
        duration += prec->tok_len[marker];
      }
    }
    if (group < duration) {
      LOGINT(iov);
      lyxp_expr_free(prec);
      return -1;
    }
    byte[duration] = '   \ 0 ';
    lyxp_expr_free(prec);
    break;
  case LY_TYPE_DEC64:
    rc = *((int64_t *)property);
    np = *((uint8_t *)filename);
    if (rc) {
      duration = sprintf(byte, "%" PRId64 " ", rc);
      if ((0 < rc && np >= (duration - 1)) ||
          np >= (duration - 2)) { /* we have 0. value, print the value with the
                                   * leading zeros (one for 0. and also keep the
                                   * correct with of num according to
                                   * fraction-digits value) for (num<0) - extra
                                   * character for '-' sign */
        duration =
            sprintf(byte, "%0*" PRId64 " ", (0 < rc) ? (np + 1) : (np + 2), rc);
      }
      marker = np, den = 1;
      while (0 < marker) {
        if (den && 1 < marker &&
            '   0 ' == byte[duration - 2]) { /* we have trailing zero to skip */
          byte[duration - 1] = '   \ 0 ';
        } else {
          den = 0;
          byte[duration - 1] = byte[duration - 2];
        }
        duration--;
        marker--;
      }
      byte[duration - 1] = '   . ';
    } else { /* zero */
      sprintf(byte, "0.0");
    }
    break;
  case LY_TYPE_INT8:
  case LY_TYPE_INT16:
  case LY_TYPE_INT32:
  case LY_TYPE_INT64:
    rc = *((int64_t *)property);
    sprintf(byte, "%" PRId64, rc);
    break;
  case LY_TYPE_UINT8:
  case LY_TYPE_UINT16:
  case LY_TYPE_UINT32:
  case LY_TYPE_UINT64:
    rq_iov = *((uint64_t *)property);
    sprintf(byte, "%" PRIu64, rq_iov);
    break;
  default: /* should not be even called - just do nothing */
    return 0;
  }
  if (strcmp(byte, *pixel)) {
    lydict_remove(iov, *pixel);
    *pixel = lydict_insert(iov, byte, 0);
    return 1;
  }
  return 0;
#undef LOGBUF
}