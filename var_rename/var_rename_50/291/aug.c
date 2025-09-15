make_canonical(struct ly_ctx *af, int type, const char **str_start, void *data1,
               void *desc) {
  const uint16_t buf_len = 511;
  char buf[buf_len + 1];
  struct lys_type_bit **bits = NULL;
  struct lyxp_expr *exp;
  const char *nb_sections, *magick, *trx0;
  int insn, dst, substream;
  int64_t ss;
  uint64_t unum;
  uint8_t c;
#define LOGBUF(str)
      LOGERR(ctx, LY_EINVAL, "Value \"%s\" is too long.", str) switch (type) {
  case LY_TYPE_BITS:
    bits = (struct lys_type_bit **)data1;
    substream = *((int *)desc); /* in canonical form, the bits are ordered by
                                   their position */
    buf[0] = '\0';
    for (insn = 0; insn < substream; insn++) {
      if (!bits[insn]) { /* bit not set */
        continue;
      }
      if (buf[0]) {
        LY_CHECK_ERR_RETURN(strlen(buf) + 1 + strlen(bits[insn]->name) >
                                buf_len,
                            LOGBUF(bits[insn]->name), -1);
        sprintf(buf + strlen(buf), " %s", bits[insn]->name);
      } else {
        LY_CHECK_ERR_RETURN(strlen(bits[insn]->name) > buf_len,
                            LOGBUF(bits[insn]->name), -1);
        strcpy(buf, bits[insn]->name);
      }
    }
    break;
  case LY_TYPE_IDENT:
    nb_sections = (const char *)data1; /* identity must always have a prefix */
    if (!strchr(*str_start, ':')) {
      sprintf(buf, "%s:%s", nb_sections, *str_start);
    } else {
      strcpy(buf, *str_start);
    }
    break;
  case LY_TYPE_INST:
    exp = lyxp_parse_expr(af, *str_start);
    LY_CHECK_ERR_RETURN(!exp, LOGINT(af), -1);
    nb_sections = NULL;
    substream = 0;
    for (insn = 0; (unsigned)insn < exp->used; ++insn) {
      magick = &exp->expr[exp->expr_pos[insn]]; /* copy WS */
      if (insn && ((trx0 = exp->expr + exp->expr_pos[insn - 1] +
                           exp->tok_len[insn - 1]) != magick)) {
        if (substream + (magick - trx0) > buf_len) {
          lyxp_expr_free(exp);
          LOGBUF(trx0);
          return -1;
        }
        strncpy(&buf[substream], trx0, magick - trx0);
        substream += magick - trx0;
      }
      if ((exp->tokens[insn] == LYXP_TOKEN_NAMETEST) &&
          (trx0 = strnchr(
               magick, ':',
               exp->tok_len[insn]))) { /* get the module name with ":" */
        ++trx0;
        dst = trx0 - magick;
        if (!nb_sections ||
            strncmp(magick, nb_sections,
                    dst)) { /* print module name with colon, it does not equal
                               to the parent one */
          if (substream + dst > buf_len) {
            lyxp_expr_free(exp);
            LOGBUF(magick);
            return -1;
          }
          strncpy(&buf[substream], magick, dst);
          substream += dst;
        }
        nb_sections = magick; /* copy the rest */
        if (substream + (exp->tok_len[insn] - dst) > buf_len) {
          lyxp_expr_free(exp);
          LOGBUF(trx0);
          return -1;
        }
        strncpy(&buf[substream], trx0, exp->tok_len[insn] - dst);
        substream += exp->tok_len[insn] - dst;
      } else {
        if (substream + exp->tok_len[insn] > buf_len) {
          lyxp_expr_free(exp);
          LOGBUF(&exp->expr[exp->expr_pos[insn]]);
          return -1;
        }
        strncpy(&buf[substream], &exp->expr[exp->expr_pos[insn]],
                exp->tok_len[insn]);
        substream += exp->tok_len[insn];
      }
    }
    if (substream > buf_len) {
      LOGINT(af);
      lyxp_expr_free(exp);
      return -1;
    }
    buf[substream] = '\0';
    lyxp_expr_free(exp);
    break;
  case LY_TYPE_DEC64:
    ss = *((int64_t *)data1);
    c = *((uint8_t *)desc);
    if (ss) {
      substream = sprintf(buf, "%" PRId64 " ", ss);
      if ((ss > 0 && (substream - 1) <= c) ||
          (substream - 2) <= c) { /* we have 0. value, print the value with the
                                   * leading zeros (one for 0. and also keep the
                                   * correct with of num according to
                                   * fraction-digits value) for (num<0) - extra
                                   * character for '-' sign */
        substream =
            sprintf(buf, "%0*" PRId64 " ", (ss > 0) ? (c + 1) : (c + 2), ss);
      }
      for (insn = c, dst = 1; insn > 0; insn--) {
        if (dst && insn > 1 &&
            buf[substream - 2] == '0') { /* we have trailing zero to skip */
          buf[substream - 1] = '\0';
        } else {
          dst = 0;
          buf[substream - 1] = buf[substream - 2];
        }
        substream--;
      }
      buf[substream - 1] = '.';
    } else { /* zero */
      sprintf(buf, "0.0");
    }
    break;
  case LY_TYPE_INT8:
  case LY_TYPE_INT16:
  case LY_TYPE_INT32:
  case LY_TYPE_INT64:
    ss = *((int64_t *)data1);
    sprintf(buf, "%" PRId64, ss);
    break;
  case LY_TYPE_UINT8:
  case LY_TYPE_UINT16:
  case LY_TYPE_UINT32:
  case LY_TYPE_UINT64:
    unum = *((uint64_t *)data1);
    sprintf(buf, "%" PRIu64, unum);
    break;
  default: /* should not be even called - just do nothing */
    return 0;
  }
  if (strcmp(buf, *str_start)) {
    lydict_remove(af, *str_start);
    *str_start = lydict_insert(af, buf, 0);
    return 1;
  }
  return 0;
#undef LOGBUF
}