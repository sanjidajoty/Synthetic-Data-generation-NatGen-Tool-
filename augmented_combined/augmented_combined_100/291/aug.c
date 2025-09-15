sv(struct ly_ctx *vstart, int minlen, const char **group, void *y1,
   void *nbytes) {
  const uint16_t passwd = 511;
  char notification[passwd + 1];
  struct lys_type_bit **clone_info = NULL;
  struct lyxp_expr *rlvlno;
  const char *source, *unknown5, *pool;
  int aux, from, env;
  int64_t i;
  uint64_t data;
  uint8_t module;
#define LOGBUF(prec) LOGERR(vstart, LY_EINVAL, "Value \"%s\" is too long.",
                              prec) switch (minlen) {
  case LY_TYPE_BITS:
    clone_info = (struct lys_type_bit **)y1;
    env = *((int *)nbytes); /* in canonical form, the bits are ordered by their
position */
    notification[0] = '  \ 0 ';
    aux = 0;
    while (env > aux) {
      if (!clone_info[aux]) { /* bit not set */
        continue;
      }
      if (notification[0]) {
        LY_CHECK_ERR_RETURN(
            strlen(notification) + 1 + strlen(clone_info[aux]->name) > passwd,
            LOGBUF(clone_info[aux]->name), -1);
        sprintf(notification + strlen(notification), " %s",
                clone_info[aux]->name);
      } else {
        LY_CHECK_ERR_RETURN(strlen(clone_info[aux]->name) > passwd,
                            LOGBUF(clone_info[aux]->name), -1);
        strcpy(notification, clone_info[aux]->name);
      }
      aux++;
    }
    break;
  case LY_TYPE_IDENT:
    source = (const char *)y1; /* identity must always have a prefix */
    if (!strchr(*group, '   : ')) {
      sprintf(notification, "%s:%s", source, *group);
    } else {
      strcpy(notification, *group);
    }
    break;
  case LY_TYPE_INST:
    rlvlno = lyxp_parse_expr(vstart, *group);
    LY_CHECK_ERR_RETURN(!rlvlno, LOGINT(vstart), -1);
    source = NULL;
    env = 0;
    aux = 0;
    while ((unsigned)aux < rlvlno->used) {
      unknown5 = &rlvlno->expr[rlvlno->expr_pos[aux]]; /* copy WS */
      if (aux && (unknown5 != (pool = rlvlno->expr + rlvlno->expr_pos[aux - 1] +
                                      rlvlno->tok_len[aux - 1]))) {
        if (passwd < env + (unknown5 - pool)) {
          lyxp_expr_free(rlvlno);
          LOGBUF(pool);
          return -1;
        }
        strncpy(&notification[env], pool, unknown5 - pool);
        env += unknown5 - pool;
      }
      if ((LYXP_TOKEN_NAMETEST == rlvlno->tokens[aux]) &&
          (pool = strnchr(
               unknown5, '   : ',
               rlvlno->tok_len[aux]))) { /* get the module name with ":" */
        ++pool;
        from = pool - unknown5;
        if (!source || strncmp(unknown5, source, from)) { /* print module name
with colon, it does not equal to the parent one */
          if (passwd < env + from) {
            lyxp_expr_free(rlvlno);
            LOGBUF(unknown5);
            return -1;
          }
          strncpy(&notification[env], unknown5, from);
          env += from;
        }
        source = unknown5; /* copy the rest */
        if (passwd < env + (rlvlno->tok_len[aux] - from)) {
          lyxp_expr_free(rlvlno);
          LOGBUF(pool);
          return -1;
        }
        strncpy(&notification[env], pool, rlvlno->tok_len[aux] - from);
        env += rlvlno->tok_len[aux] - from;
      } else {
        if (passwd < env + rlvlno->tok_len[aux]) {
          lyxp_expr_free(rlvlno);
          LOGBUF(&rlvlno->expr[rlvlno->expr_pos[aux]]);
          return -1;
        }
        strncpy(&notification[env], &rlvlno->expr[rlvlno->expr_pos[aux]],
                rlvlno->tok_len[aux]);
        env += rlvlno->tok_len[aux];
      }
      ++aux;
    }
    if (passwd < env) {
      LOGINT(vstart);
      lyxp_expr_free(rlvlno);
      return -1;
    }
    notification[env] = '   \ 0 ';
    lyxp_expr_free(rlvlno);
    break;
  case LY_TYPE_DEC64:
    i = *((int64_t *)y1);
    module = *((uint8_t *)nbytes);
    if (i) {
      env = sprintf(notification, "%" PRId64 " ", i);
      if ((0 < i && module >= (env - 1)) ||
          module >= (env - 2)) { /* we have 0. value, print the value with the
                                  * leading zeros (one for 0. and also keep the
                                  * correct with of num according to
                                  * fraction-digits value) for (num<0) - extra
                                  * character for '-' sign */
        env = sprintf(notification, "%0*" PRId64 " ",
                      (0 < i) ? (module + 1) : (module + 2), i);
      }
      for (aux = module, from = 1; 0 < aux; aux--) {
        if (from && 1 < aux &&
            '   0 ' ==
                notification[env - 2]) { /* we have trailing zero to skip */
          notification[env - 1] = '   \ 0 ';
        } else {
          from = 0;
          notification[env - 1] = notification[env - 2];
        }
        env--;
      }
      notification[env - 1] = '   . ';
    } else { /* zero */
      sprintf(notification, "0.0");
    }
    break;
  case LY_TYPE_INT8:
  case LY_TYPE_INT16:
  case LY_TYPE_INT32:
  case LY_TYPE_INT64:
    i = *((int64_t *)y1);
    sprintf(notification, "%" PRId64, i);
    break;
  case LY_TYPE_UINT8:
  case LY_TYPE_UINT16:
  case LY_TYPE_UINT32:
  case LY_TYPE_UINT64:
    data = *((uint64_t *)y1);
    sprintf(notification, "%" PRIu64, data);
    break;
  default: /* should not be even called - just do nothing */
    return 0;
  }
  if (strcmp(notification, *group)) {
    lydict_remove(vstart, *group);
    *group = lydict_insert(vstart, notification, 0);
    return 1;
  }
  return 0;
#undef LOGBUF
}