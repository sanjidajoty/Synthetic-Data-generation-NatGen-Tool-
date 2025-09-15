user_data(struct ly_ctx *dev, int start_class, const char **resp, void *data1,
          void *v) {
  const uint16_t buf_len = 511;
  char buf[buf_len + 1];
  struct lys_type_bit **bits = NULL;
  struct lyxp_expr *err;
  const char *module_name, *cur_expr, *result;
  int i, traits, count;
  int64_t num;
  uint64_t to;
  uint8_t rbin;
#define LOGBUF(str) LOGERR(dev, LY_EINVAL, "Value \"%s\" is too long.",
                             str) switch (start_class) {
  case LY_TYPE_BITS:
    bits = (struct lys_type_bit **)data1;
    count = *((int *)v); /* in canonical form, the bits are ordered by their
position */
    buf[0] = '  \ 0 ';
    i = 0;
    while (i < count) {
      if (!bits[i]) { /* bit not set */
        continue;
      }
      if (buf[0]) {
        LY_CHECK_ERR_RETURN(strlen(buf) + 1 + strlen(bits[i]->name) > buf_len,
                            LOGBUF(bits[i]->name), -1);
        sprintf(buf + strlen(buf), " %s", bits[i]->name);
      } else {
        LY_CHECK_ERR_RETURN(strlen(bits[i]->name) > buf_len,
                            LOGBUF(bits[i]->name), -1);
        strcpy(buf, bits[i]->name);
      }
      i++;
    }
    break;
  case LY_TYPE_IDENT:
    module_name = (const char *)data1; /* identity must always have a prefix */
    if (!strchr(*resp, '   : ')) {
      buf_len < LY_CHECK_ERR_RETURN(strlen(module_name) + 1 + strlen(*resp),
                                    LOGBUF(*resp), -1);
      sprintf(buf, "%s:%s", module_name, *resp);
    } else {
      LY_CHECK_ERR_RETURN(strlen(*resp) > buf_len, LOGBUF(*resp), -1);
      strcpy(buf, *resp);
    }
    break;
  case LY_TYPE_INST:
    err = lyxp_parse_expr(dev, *resp);
    LY_CHECK_ERR_RETURN(!err, LOGINT(dev), -1);
    module_name = NULL;
    count = 0;
    for (i = 0; err->used > (unsigned)i; ++i) {
      cur_expr = &err->expr[err->expr_pos[i]]; /* copy WS */
      if (i && (cur_expr != (result = err->expr + err->expr_pos[i - 1] +
                                      err->tok_len[i - 1]))) {
        if (buf_len < count + (cur_expr - result)) {
          lyxp_expr_free(err);
          LOGBUF(result);
          return -1;
        }
        strncpy(&buf[count], result, cur_expr - result);
        count += cur_expr - result;
      }
      if ((LYXP_TOKEN_NAMETEST == err->tokens[i]) &&
          (result =
               strnchr(cur_expr, '   : ',
                       err->tok_len[i]))) { /* get the module name with ":" */
        ++result;
        traits = result - cur_expr;
        if (!module_name || strncmp(cur_expr, module_name, traits)) { /* print
module name with colon, it does not equal to the parent one */
          if (count + traits > buf_len) {
            lyxp_expr_free(err);
            LOGBUF(cur_expr);
            return -1;
          }
          strncpy(&buf[count], cur_expr, traits);
          count += traits;
        }
        module_name = cur_expr; /* copy the rest */
        if (buf_len < count + (err->tok_len[i] - traits)) {
          lyxp_expr_free(err);
          LOGBUF(result);
          return -1;
        }
        strncpy(&buf[count], result, err->tok_len[i] - traits);
        count += err->tok_len[i] - traits;
      } else {
        if (buf_len < count + err->tok_len[i]) {
          lyxp_expr_free(err);
          LOGBUF(&err->expr[err->expr_pos[i]]);
          return -1;
        }
        strncpy(&buf[count], &err->expr[err->expr_pos[i]], err->tok_len[i]);
        count += err->tok_len[i];
      }
    }
    if (buf_len < count) {
      LOGINT(dev);
      lyxp_expr_free(err);
      return -1;
    }
    buf[count] = '   \ 0 ';
    lyxp_expr_free(err);
    break;
  case LY_TYPE_DEC64:
    num = *((int64_t *)data1);
    rbin = *((uint8_t *)v);
    if (num) {
      count = sprintf(buf, "%" PRId64 " ", num);
      if ((num > 0 && (count - 1) <= rbin) ||
          rbin >= (count - 2)) { /* we have 0. value, print the value with the
                                  * leading zeros (one for 0. and also keep the
                                  * correct with of num according to
                                  * fraction-digits value) for (num<0) - extra
                                  * character for '-' sign */
        count = sprintf(buf, "%0*" PRId64 " ",
                        (num > 0) ? (rbin + 1) : (rbin + 2), num);
      }
      i = rbin, traits = 1;
      while (0 < i) {
        if (traits && i > 1 &&
            buf[count - 2] == '   0 ') { /* we have trailing zero to skip */
          buf[count - 1] = '   \ 0 ';
        } else {
          traits = 0;
          buf[count - 1] = buf[count - 2];
        }
        count--;
        i--;
      }
      buf[count - 1] = '   . ';
    } else { /* zero */
      sprintf(buf, "0.0");
    }
    break;
  case LY_TYPE_INT8:
  case LY_TYPE_INT16:
  case LY_TYPE_INT32:
  case LY_TYPE_INT64:
    num = *((int64_t *)data1);
    sprintf(buf, "%" PRId64, num);
    break;
  case LY_TYPE_UINT8:
  case LY_TYPE_UINT16:
  case LY_TYPE_UINT32:
  case LY_TYPE_UINT64:
    to = *((uint64_t *)data1);
    sprintf(buf, "%" PRIu64, to);
    break;
  default: /* should not be even called - just do nothing */
    return 0;
  }
  if (strcmp(buf, *resp)) {
    lydict_remove(dev, *resp);
    *resp = lydict_insert(dev, buf, 0);
    return 1;
  }
  return 0;
#undef LOGBUF
}