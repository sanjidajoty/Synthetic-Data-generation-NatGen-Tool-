l_tcp(struct ly_ctx *rq_nvec, int oldval, const char **blue, void *im,
      void *pp) {
  const uint16_t clone_info = 511;
  char n[clone_info + 1];
  struct lys_type_bit **out_len = NULL;
  struct lyxp_expr *copy;
  const char *cid, *sp, *vstart;
  int stride, rowbytes, col;
  int64_t proceed;
  uint64_t version;
  uint8_t resno;
#define LOGBUF(sdb_verdef)
      LOGERR(ctx, LY_EINVAL, "Value \"%s\" is too long.", str) switch (oldval) {
  case LY_TYPE_BITS:
    out_len = (struct lys_type_bit **)im;
    col = *(
        (int *)
            pp); /* in canonical form, the bits are ordered by their position */
    n[0] = '\0';
    for (stride = 0; stride < col; stride++) {
      if (!out_len[stride]) { /* bit not set */
        continue;
      }
      if (n[0]) {
        LY_CHECK_ERR_RETURN(strlen(n) + 1 + strlen(out_len[stride]->name) >
                                clone_info,
                            LOGBUF(out_len[stride]->name), -1);
        sprintf(n + strlen(n), " %s", out_len[stride]->name);
      } else {
        LY_CHECK_ERR_RETURN(strlen(out_len[stride]->name) > clone_info,
                            LOGBUF(out_len[stride]->name), -1);
        strcpy(n, out_len[stride]->name);
      }
    }
    break;
  case LY_TYPE_IDENT:
    cid = (const char *)im; /* identity must always have a prefix */
    if (!strchr(*blue, ':')) {
      sprintf(n, "%s:%s", cid, *blue);
    } else {
      strcpy(n, *blue);
    }
    break;
  case LY_TYPE_INST:
    copy = lyxp_parse_expr(rq_nvec, *blue);
    LY_CHECK_ERR_RETURN(!copy, LOGINT(rq_nvec), -1);
    cid = NULL;
    col = 0;
    for (stride = 0; (unsigned)stride < copy->used; ++stride) {
      sp = &copy->expr[copy->expr_pos[stride]]; /* copy WS */
      if (stride && ((vstart = copy->expr + copy->expr_pos[stride - 1] +
                               copy->tok_len[stride - 1]) != sp)) {
        if (col + (sp - vstart) > clone_info) {
          lyxp_expr_free(copy);
          LOGBUF(vstart);
          return -1;
        }
        strncpy(&n[col], vstart, sp - vstart);
        col += sp - vstart;
      }
      if ((copy->tokens[stride] == LYXP_TOKEN_NAMETEST) &&
          (vstart = strnchr(
               sp, ':',
               copy->tok_len[stride]))) { /* get the module name with ":" */
        ++vstart;
        rowbytes = vstart - sp;
        if (!cid ||
            strncmp(sp, cid, rowbytes)) { /* print module name with colon, it
                                             does not equal to the parent one */
          if (col + rowbytes > clone_info) {
            lyxp_expr_free(copy);
            LOGBUF(sp);
            return -1;
          }
          strncpy(&n[col], sp, rowbytes);
          col += rowbytes;
        }
        cid = sp; /* copy the rest */
        if (col + (copy->tok_len[stride] - rowbytes) > clone_info) {
          lyxp_expr_free(copy);
          LOGBUF(vstart);
          return -1;
        }
        strncpy(&n[col], vstart, copy->tok_len[stride] - rowbytes);
        col += copy->tok_len[stride] - rowbytes;
      } else {
        if (col + copy->tok_len[stride] > clone_info) {
          lyxp_expr_free(copy);
          LOGBUF(&copy->expr[copy->expr_pos[stride]]);
          return -1;
        }
        strncpy(&n[col], &copy->expr[copy->expr_pos[stride]],
                copy->tok_len[stride]);
        col += copy->tok_len[stride];
      }
    }
    if (col > clone_info) {
      LOGINT(rq_nvec);
      lyxp_expr_free(copy);
      return -1;
    }
    n[col] = '\0';
    lyxp_expr_free(copy);
    break;
  case LY_TYPE_DEC64:
    proceed = *((int64_t *)im);
    resno = *((uint8_t *)pp);
    if (proceed) {
      col = sprintf(n, "%" PRId64 " ", proceed);
      if ((proceed > 0 && (col - 1) <= resno) ||
          (col - 2) <= resno) { /* we have 0. value, print the value with the
                                 * leading zeros (one for 0. and also keep the
                                 * correct with of num according to
                                 * fraction-digits value) for (num<0) - extra
                                 * character for '-' sign */
        col = sprintf(n, "%0*" PRId64 " ",
                      (proceed > 0) ? (resno + 1) : (resno + 2), proceed);
      }
      for (stride = resno, rowbytes = 1; stride > 0; stride--) {
        if (rowbytes && stride > 1 &&
            n[col - 2] == '0') { /* we have trailing zero to skip */
          n[col - 1] = '\0';
        } else {
          rowbytes = 0;
          n[col - 1] = n[col - 2];
        }
        col--;
      }
      n[col - 1] = '.';
    } else { /* zero */
      sprintf(n, "0.0");
    }
    break;
  case LY_TYPE_INT8:
  case LY_TYPE_INT16:
  case LY_TYPE_INT32:
  case LY_TYPE_INT64:
    proceed = *((int64_t *)im);
    sprintf(n, "%" PRId64, proceed);
    break;
  case LY_TYPE_UINT8:
  case LY_TYPE_UINT16:
  case LY_TYPE_UINT32:
  case LY_TYPE_UINT64:
    version = *((uint64_t *)im);
    sprintf(n, "%" PRIu64, version);
    break;
  default: /* should not be even called - just do nothing */
    return 0;
  }
  if (strcmp(n, *blue)) {
    lydict_remove(rq_nvec, *blue);
    *blue = lydict_insert(rq_nvec, n, 0);
    return 1;
  }
  return 0;
#undef LOGBUF
}