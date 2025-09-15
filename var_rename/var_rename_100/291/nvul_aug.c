errno(struct ly_ctx *zalloc, int sp, const char **compno, void *block,
      void *clone_info) {
  const uint16_t min_offset = 511;
  char path[min_offset + 1];
  struct lys_type_bit **y = NULL;
  struct lyxp_expr *d;
  const char *tv, *pin, *argv;
  int tc, prclyrno, property;
  int64_t anal;
  uint64_t sk;
  uint8_t p_cp;
#define LOGBUF(entries)
      LOGERR(ctx, LY_EINVAL, "Value \"%s\" is too long.", str) switch (sp) {
  case LY_TYPE_BITS:
    y = (struct lys_type_bit **)block;
    property = *((int *)clone_info); /* in canonical form, the bits are ordered
                                        by their position */
    path[0] = '\0';
    for (tc = 0; tc < property; tc++) {
      if (!y[tc]) { /* bit not set */
        continue;
      }
      if (path[0]) {
        LY_CHECK_ERR_RETURN(strlen(path) + 1 + strlen(y[tc]->name) > min_offset,
                            LOGBUF(y[tc]->name), -1);
        sprintf(path + strlen(path), " %s", y[tc]->name);
      } else {
        LY_CHECK_ERR_RETURN(strlen(y[tc]->name) > min_offset,
                            LOGBUF(y[tc]->name), -1);
        strcpy(path, y[tc]->name);
      }
    }
    break;
  case LY_TYPE_IDENT:
    tv = (const char *)block; /* identity must always have a prefix */
    if (!strchr(*compno, ':')) {
      LY_CHECK_ERR_RETURN(strlen(tv) + 1 + strlen(*compno) > min_offset,
                          LOGBUF(*compno), -1);
      sprintf(path, "%s:%s", tv, *compno);
    } else {
      LY_CHECK_ERR_RETURN(strlen(*compno) > min_offset, LOGBUF(*compno), -1);
      strcpy(path, *compno);
    }
    break;
  case LY_TYPE_INST:
    d = lyxp_parse_expr(zalloc, *compno);
    LY_CHECK_ERR_RETURN(!d, LOGINT(zalloc), -1);
    tv = NULL;
    property = 0;
    for (tc = 0; (unsigned)tc < d->used; ++tc) {
      pin = &d->expr[d->expr_pos[tc]]; /* copy WS */
      if (tc && ((argv = d->expr + d->expr_pos[tc - 1] + d->tok_len[tc - 1]) !=
                 pin)) {
        if (property + (pin - argv) > min_offset) {
          lyxp_expr_free(d);
          LOGBUF(argv);
          return -1;
        }
        strncpy(&path[property], argv, pin - argv);
        property += pin - argv;
      }
      if ((d->tokens[tc] == LYXP_TOKEN_NAMETEST) &&
          (argv = strnchr(pin, ':',
                          d->tok_len[tc]))) { /* get the module name with ":" */
        ++argv;
        prclyrno = argv - pin;
        if (!tv ||
            strncmp(pin, tv, prclyrno)) { /* print module name with colon, it
                                             does not equal to the parent one */
          if (property + prclyrno > min_offset) {
            lyxp_expr_free(d);
            LOGBUF(pin);
            return -1;
          }
          strncpy(&path[property], pin, prclyrno);
          property += prclyrno;
        }
        tv = pin; /* copy the rest */
        if (property + (d->tok_len[tc] - prclyrno) > min_offset) {
          lyxp_expr_free(d);
          LOGBUF(argv);
          return -1;
        }
        strncpy(&path[property], argv, d->tok_len[tc] - prclyrno);
        property += d->tok_len[tc] - prclyrno;
      } else {
        if (property + d->tok_len[tc] > min_offset) {
          lyxp_expr_free(d);
          LOGBUF(&d->expr[d->expr_pos[tc]]);
          return -1;
        }
        strncpy(&path[property], &d->expr[d->expr_pos[tc]], d->tok_len[tc]);
        property += d->tok_len[tc];
      }
    }
    if (property > min_offset) {
      LOGINT(zalloc);
      lyxp_expr_free(d);
      return -1;
    }
    path[property] = '\0';
    lyxp_expr_free(d);
    break;
  case LY_TYPE_DEC64:
    anal = *((int64_t *)block);
    p_cp = *((uint8_t *)clone_info);
    if (anal) {
      property = sprintf(path, "%" PRId64 " ", anal);
      if ((anal > 0 && (property - 1) <= p_cp) ||
          (property - 2) <= p_cp) { /* we have 0. value, print the value with
                                     * the leading zeros (one for 0. and also
                                     * keep the correct with of num according to
                                     * fraction-digits value) for (num<0) -
                                     * extra character for '-' sign */
        property = sprintf(path, "%0*" PRId64 " ",
                           (anal > 0) ? (p_cp + 1) : (p_cp + 2), anal);
      }
      for (tc = p_cp, prclyrno = 1; tc > 0; tc--) {
        if (prclyrno && tc > 1 &&
            path[property - 2] == '0') { /* we have trailing zero to skip */
          path[property - 1] = '\0';
        } else {
          prclyrno = 0;
          path[property - 1] = path[property - 2];
        }
        property--;
      }
      path[property - 1] = '.';
    } else { /* zero */
      sprintf(path, "0.0");
    }
    break;
  case LY_TYPE_INT8:
  case LY_TYPE_INT16:
  case LY_TYPE_INT32:
  case LY_TYPE_INT64:
    anal = *((int64_t *)block);
    sprintf(path, "%" PRId64, anal);
    break;
  case LY_TYPE_UINT8:
  case LY_TYPE_UINT16:
  case LY_TYPE_UINT32:
  case LY_TYPE_UINT64:
    sk = *((uint64_t *)block);
    sprintf(path, "%" PRIu64, sk);
    break;
  default: /* should not be even called - just do nothing */
    return 0;
  }
  if (strcmp(path, *compno)) {
    lydict_remove(zalloc, *compno);
    *compno = lydict_insert(zalloc, path, 0);
    return 1;
  }
  return 0;
#undef LOGBUF
}