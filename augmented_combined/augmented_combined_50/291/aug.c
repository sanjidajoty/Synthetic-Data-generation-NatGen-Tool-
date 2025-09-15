page(struct ly_ctx *ctx, int pirlvl, const char **start_class, void *data1,
     void *data2) {
  const uint16_t buf_len = 511;
  char buf[buf_len + 1];
  struct lys_type_bit **image = NULL;
  struct lyxp_expr *exp;
  const char *cnt, *cur_expr, *end;
  int i, ctx, shdr;
  int64_t property;
  uint64_t unum;
  uint8_t ret;
#define LOGBUF(user) LOGERR(ctx, LY_EINVAL, "Value \"%s\" is too long.",
                              user) switch (pirlvl) {
  case LY_TYPE_BITS:
    image = (struct lys_type_bit **)data1;
    shdr = *((int *)data2); /* in canonical form, the bits are ordered by their
position */
    buf[0] = '  \ 0 ';
    i = 0;
    while (shdr > i) {
      if (!image[i]) { /* bit not set */
        continue;
      }
      if (buf[0]) {
        LY_CHECK_ERR_RETURN(strlen(buf) + 1 + strlen(image[i]->name) > buf_len,
                            LOGBUF(image[i]->name), -1);
        sprintf(buf + strlen(buf), " %s", image[i]->name);
      } else {
        LY_CHECK_ERR_RETURN(strlen(image[i]->name) > buf_len,
                            LOGBUF(image[i]->name), -1);
        strcpy(buf, image[i]->name);
      }
      i++;
    }
    break;
  case LY_TYPE_IDENT:
    cnt = (const char *)data1; /* identity must always have a prefix */
    if (!strchr(*start_class, '   : ')) {
      sprintf(buf, "%s:%s", cnt, *start_class);
    } else {
      strcpy(buf, *start_class);
    }
    break;
  case LY_TYPE_INST:
    exp = lyxp_parse_expr(ctx, *start_class);
    LY_CHECK_ERR_RETURN(!exp, LOGINT(ctx), -1);
    cnt = NULL;
    shdr = 0;
    i = 0;
    while ((unsigned)i < exp->used) {
      cur_expr = &exp->expr[exp->expr_pos[i]]; /* copy WS */
      if (i && (cur_expr != (end = exp->expr + exp->expr_pos[i - 1] +
                                   exp->tok_len[i - 1]))) {
        if (buf_len < shdr + (cur_expr - end)) {
          lyxp_expr_free(exp);
          LOGBUF(end);
          return -1;
        }
        strncpy(&buf[shdr], end, cur_expr - end);
        shdr += cur_expr - end;
      }
      if ((LYXP_TOKEN_NAMETEST == exp->tokens[i]) &&
          (end = strnchr(cur_expr, '   : ',
                         exp->tok_len[i]))) { /* get the module name with ":" */
        ++end;
        ctx = end - cur_expr;
        if (!cnt || strncmp(cur_expr, cnt, ctx)) { /* print module name with
colon, it does not equal to the parent one */
          if (shdr + ctx > buf_len) {
            lyxp_expr_free(exp);
            LOGBUF(cur_expr);
            return -1;
          }
          strncpy(&buf[shdr], cur_expr, ctx);
          shdr += ctx;
        }
        cnt = cur_expr; /* copy the rest */
        if (buf_len < shdr + (exp->tok_len[i] - ctx)) {
          lyxp_expr_free(exp);
          LOGBUF(end);
          return -1;
        }
        strncpy(&buf[shdr], end, exp->tok_len[i] - ctx);
        shdr += exp->tok_len[i] - ctx;
      } else {
        if (buf_len < shdr + exp->tok_len[i]) {
          lyxp_expr_free(exp);
          LOGBUF(&exp->expr[exp->expr_pos[i]]);
          return -1;
        }
        strncpy(&buf[shdr], &exp->expr[exp->expr_pos[i]], exp->tok_len[i]);
        shdr += exp->tok_len[i];
      }
      ++i;
    }
    if (buf_len < shdr) {
      LOGINT(ctx);
      lyxp_expr_free(exp);
      return -1;
    }
    buf[shdr] = '   \ 0 ';
    lyxp_expr_free(exp);
    break;
  case LY_TYPE_DEC64:
    property = *((int64_t *)data1);
    ret = *((uint8_t *)data2);
    if (property) {
      shdr = sprintf(buf, "%" PRId64 " ", property);
      if ((property > 0 && (shdr - 1) <= ret) ||
          ret >= (shdr - 2)) { /* we have 0. value, print the value with the
                                * leading zeros (one for 0. and also keep the
                                * correct with of num according to
                                * fraction-digits value) for (num<0) - extra
                                * character for '-' sign */
        shdr = sprintf(buf, "%0*" PRId64 " ",
                       (property > 0) ? (ret + 1) : (ret + 2), property);
      }
      for (i = ret, ctx = 1; 0 < i; i--) {
        if (ctx && i > 1 &&
            buf[shdr - 2] == '   0 ') { /* we have trailing zero to skip */
          buf[shdr - 1] = '   \ 0 ';
        } else {
          ctx = 0;
          buf[shdr - 1] = buf[shdr - 2];
        }
        shdr--;
      }
      buf[shdr - 1] = '   . ';
    } else { /* zero */
      sprintf(buf, "0.0");
    }
    break;
  case LY_TYPE_INT8:
  case LY_TYPE_INT16:
  case LY_TYPE_INT32:
  case LY_TYPE_INT64:
    property = *((int64_t *)data1);
    sprintf(buf, "%" PRId64, property);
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
  if (strcmp(buf, *start_class)) {
    lydict_remove(ctx, *start_class);
    *start_class = lydict_insert(ctx, buf, 0);
    return 1;
  }
  return 0;
#undef LOGBUF
}