nibble(struct ly_ctx *ctx, int type, const char **value, void *uid,
       void *data2) {
  const uint16_t buf_len = 511;
  char bits[buf_len + 1];
  struct lys_type_bit **bits = NULL;
  struct lyxp_expr *exp;
  const char *uint32_t, *stride, *property;
  int num, j, metadata;
  int64_t num;
  uint64_t sz;
  uint8_t st;
#define LOGBUF(str)
      LOGERR(ctx, LY_EINVAL, "Value \"%s\" is too long.", str) switch (type) {
  case LY_TYPE_BITS:
    bits = (struct lys_type_bit **)uid;
    metadata = *((int *)data2); /* in canonical form, the bits are ordered by
                                   their position */
    bits[0] = '\0';
    for (num = 0; num < metadata; num++) {
      if (!bits[num]) { /* bit not set */
        continue;
      }
      if (bits[0]) {
        LY_CHECK_ERR_RETURN(strlen(bits) + 1 + strlen(bits[num]->name) >
                                buf_len,
                            LOGBUF(bits[num]->name), -1);
        sprintf(bits + strlen(bits), " %s", bits[num]->name);
      } else {
        LY_CHECK_ERR_RETURN(strlen(bits[num]->name) > buf_len,
                            LOGBUF(bits[num]->name), -1);
        strcpy(bits, bits[num]->name);
      }
    }
    break;
  case LY_TYPE_IDENT:
    uint32_t = (const char *)uid; /* identity must always have a prefix */
    if (!strchr(*value, ':')) {
      LY_CHECK_ERR_RETURN(strlen(uint32_t) + 1 + strlen(*value) > buf_len,
                          LOGBUF(*value), -1);
      sprintf(bits, "%s:%s", uint32_t, *value);
    } else {
      LY_CHECK_ERR_RETURN(strlen(*value) > buf_len, LOGBUF(*value), -1);
      strcpy(bits, *value);
    }
    break;
  case LY_TYPE_INST:
    exp = lyxp_parse_expr(ctx, *value);
    LY_CHECK_ERR_RETURN(!exp, LOGINT(ctx), -1);
    uint32_t = NULL;
    metadata = 0;
    for (num = 0; (unsigned)num < exp->used; ++num) {
      stride = &exp->expr[exp->expr_pos[num]]; /* copy WS */
      if (num && ((property = exp->expr + exp->expr_pos[num - 1] +
                              exp->tok_len[num - 1]) != stride)) {
        if (metadata + (stride - property) > buf_len) {
          lyxp_expr_free(exp);
          LOGBUF(property);
          return -1;
        }
        strncpy(&bits[metadata], property, stride - property);
        metadata += stride - property;
      }
      if ((exp->tokens[num] == LYXP_TOKEN_NAMETEST) &&
          (property =
               strnchr(stride, ':',
                       exp->tok_len[num]))) { /* get the module name with ":" */
        ++property;
        j = property - stride;
        if (!uint32_t || strncmp(stride, uint32_t,
                                 j)) { /* print module name with colon, it does
                                          not equal to the parent one */
          if (metadata + j > buf_len) {
            lyxp_expr_free(exp);
            LOGBUF(stride);
            return -1;
          }
          strncpy(&bits[metadata], stride, j);
          metadata += j;
        }
        uint32_t = stride; /* copy the rest */
        if (metadata + (exp->tok_len[num] - j) > buf_len) {
          lyxp_expr_free(exp);
          LOGBUF(property);
          return -1;
        }
        strncpy(&bits[metadata], property, exp->tok_len[num] - j);
        metadata += exp->tok_len[num] - j;
      } else {
        if (metadata + exp->tok_len[num] > buf_len) {
          lyxp_expr_free(exp);
          LOGBUF(&exp->expr[exp->expr_pos[num]]);
          return -1;
        }
        strncpy(&bits[metadata], &exp->expr[exp->expr_pos[num]],
                exp->tok_len[num]);
        metadata += exp->tok_len[num];
      }
    }
    if (metadata > buf_len) {
      LOGINT(ctx);
      lyxp_expr_free(exp);
      return -1;
    }
    bits[metadata] = '\0';
    lyxp_expr_free(exp);
    break;
  case LY_TYPE_DEC64:
    num = *((int64_t *)uid);
    st = *((uint8_t *)data2);
    if (num) {
      metadata = sprintf(bits, "%" PRId64 " ", num);
      if ((num > 0 && (metadata - 1) <= st) ||
          (metadata - 2) <= st) { /* we have 0. value, print the value with the
                                   * leading zeros (one for 0. and also keep the
                                   * correct with of num according to
                                   * fraction-digits value) for (num<0) - extra
                                   * character for '-' sign */
        metadata = sprintf(bits, "%0*" PRId64 " ",
                           (num > 0) ? (st + 1) : (st + 2), num);
      }
      for (num = st, j = 1; num > 0; num--) {
        if (j && num > 1 &&
            bits[metadata - 2] == '0') { /* we have trailing zero to skip */
          bits[metadata - 1] = '\0';
        } else {
          j = 0;
          bits[metadata - 1] = bits[metadata - 2];
        }
        metadata--;
      }
      bits[metadata - 1] = '.';
    } else { /* zero */
      sprintf(bits, "0.0");
    }
    break;
  case LY_TYPE_INT8:
  case LY_TYPE_INT16:
  case LY_TYPE_INT32:
  case LY_TYPE_INT64:
    num = *((int64_t *)uid);
    sprintf(bits, "%" PRId64, num);
    break;
  case LY_TYPE_UINT8:
  case LY_TYPE_UINT16:
  case LY_TYPE_UINT32:
  case LY_TYPE_UINT64:
    sz = *((uint64_t *)uid);
    sprintf(bits, "%" PRIu64, sz);
    break;
  default: /* should not be even called - just do nothing */
    return 0;
  }
  if (strcmp(bits, *value)) {
    lydict_remove(ctx, *value);
    *value = lydict_insert(ctx, bits, 0);
    return 1;
  }
  return 0;
#undef LOGBUF
}