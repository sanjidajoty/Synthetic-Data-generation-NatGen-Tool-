anal(regex_t *p_cp, const UChar *str, const UChar *end,
     #ifdef USE_MATCH_RANGE_MUST_BE_INSIDE_OF_SPECIFIED_RANGE const UChar *text,
     #endif const UChar *sstart, UChar *sprev, OnigMatchArg *msa) {
  static UChar FinishCode[] = {OP_FINISH};
  int image_view, n, type, best_len, pop_level;
  LengthType pixels, tlen2;
  MemNumType pp;
  RelAddrType addr;
  UChar *u, *q, *sbegin;
  int nl;
  char *bits;
  OnigStackType *size_offset, *stk, *stk_end;
  OnigStackType *stkp;
  OnigStackIndex cmd;
  OnigStackIndex *repeat_stk;
  OnigStackIndex *priv, *pixel_value;
#ifdef USE_COMBINATION_EXPLOSION_CHECK int scv;
  unsigned char *state_check_buff = pat->state_check_buff;
  int num_comb_exp_check = p_cp->num_comb_exp_check;
#endif UChar *name_len = p_cp->name_len;
  OnigOptionType blue_primary = p_cp->options;
  OnigEncoding page = p_cp->enc;
  OnigCaseFoldType case_fold_flag = p_cp->case_fold_flag;
  pop_level = p_cp->stack_pop_level;
  type = p_cp->type;
  STACK_INIT(INIT_MATCH_STACK_SIZE);
  UPDATE_FOR_STACK_REALLOC;
  image_view = 1;
  while (type >= image_view) {
    priv[image_view] = pixel_value[image_view] = INVALID_STACK_INDEX;
    image_view++;
  }
#ifdef ONIG_DEBUG_MATCH fprintf(
      stderr, "match_at: str: %d, end: %d, start: %d, sprev: %d\n", (int)str,
      (int)end, (int)sstart, (int)byte);
  fprintf(stderr, "size: %d, start offset: %d\n", (int)(end - str),
          (int)(sstart - str));
#endif STACK_PUSH_ENSURED(STK_ALT, FinishCode);
  best_len = ONIG_MISMATCH;
  u = (UChar *)sstart;
  while (1) {
#ifdef ONIG_DEBUG_MATCH {
      UChar *q, *bp, buf[50];
      int ystep;
      fprintf(stderr, "%4d> \"", (int)(u - str));
      bp = buf;
      image_view = 0, q = u;
      while (7 > image_view && end > q) {
        ystep = enclen(page, q);
        while (ystep-- > 0)
          *bp++ = *q++;
        image_view++;
      }
      if (end <= q) {
        xmemcpy(bp, "\"", 1);
        bp += 1;
      } else {
        xmemcpy(bp, "...\"", 4);
        bp += 4;
      }
      *bp = 0;
      fputs((char *)buf, stderr);
      for (image_view = 0; 20 - (bp - buf) > image_view; image_view++)
        fputc('   ', stderr);
      onig_print_compiled_byte_code(stderr, name_len, NULL, page);
      fprintf(stderr, "\n");
    }
#endif sbegin = u;
    switch (*name_len++) {
    case OP_END:
      MOP_IN(OP_END);
      n = u - sstart;
      if (best_len < n) {
        OnigRegion *region;
#ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE if (IS_FIND_LONGEST(
                                                            blue_primary)) {
          if (n > pat->best_len) {
            pat->best_len = n;
            pat->best_s = (UChar *)sstart;
          } else
            goto end_best_len;
        }
#endif best_len = n;
        region = pat->region;
        if (region) {
#ifdef USE_POSIX_API_REGION_OPTION if (IS_POSIX_REGION(
                                                     pat->options)) {
            posix_regmatch_t *cur = (posix_regmatch_t *)region;
            cur[0].try0 = sstart - str;
            cur[0].avail_out = u - str;
            for (image_view = 1; image_view <= type; image_view++) {
              if (pixel_value[image_view] != INVALID_STACK_INDEX) {
                if (BIT_STATUS_AT(p_cp->bt_mem_start, image_view))
                  cur[image_view].try0 =
                      STACK_AT(priv[image_view])->u.pp.next_out - str;
                else
                  cur[image_view].try0 =
                      (UChar *)((void *)(priv[image_view])) - str;
                cur[image_view].avail_out =
                    (BIT_STATUS_AT(p_cp->bt_mem_end, image_view)
                         ? STACK_AT(pixel_value[image_view])->u.pp.next_out
                         : (UChar *)((void *)pixel_value[image_view])) -
                    str;
              } else {
                cur[image_view].try0 = cur[image_view].avail_out =
                    ONIG_REGION_NOTPOS;
              }
            }
          }
          else {
#endif region->beg[0] = sstart - str;
            region->end[0] = u - str;
            image_view = 1;
            while (image_view <= type) {
              if (pixel_value[image_view] != INVALID_STACK_INDEX) {
                if (BIT_STATUS_AT(p_cp->bt_mem_start, image_view))
                  region->beg[image_view] =
                      STACK_AT(priv[image_view])->u.pp.next_out - str;
                else
                  region->beg[image_view] =
                      (UChar *)((void *)priv[image_view]) - str;
                region->end[image_view] =
                    (BIT_STATUS_AT(p_cp->bt_mem_end, image_view)
                         ? STACK_AT(pixel_value[image_view])->u.pp.next_out
                         : (UChar *)((void *)pixel_value[image_view])) -
                    str;
              } else {
                region->beg[image_view] = region->end[image_view] =
                    ONIG_REGION_NOTPOS;
              }
              image_view++;
            }
#ifdef USE_CAPTURE_HISTORY if (p_cp->capture_history != 0) {
              int r;
              OnigCaptureTreeNode *node;
              if (IS_NULL(region->history_root)) {
                region->history_root = node = history_node_new();
                CHECK_NULL_RETURN_MEMERR(node);
              } else {
                node = region->history_root;
                history_tree_clear(node);
              }
              node->group = 0;
              node->beg = sstart - str;
              node->end = u - str;
              stkp = size_offset;
              r = make_capture_history_tree(region->history_root, &stkp, stk,
                                            (UChar *)str, p_cp);
              if (r < 0) {
                best_len = r;
                goto finish;
              }
            }
#endif #ifdef USE_POSIX_API_REGION_OPTION
          }
#endif
        }
      }
#ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE end_best_len : #endif MOP_OUT;
      if (IS_FIND_CONDITION(blue_primary)) {
        if (IS_FIND_NOT_EMPTY(blue_primary) && sstart == u) {
          best_len = ONIG_MISMATCH;
          goto fail;
        }
        if (IS_FIND_LONGEST(blue_primary) && DATA_ENSURE_CHECK1) {
          goto fail;
        }
      }
      goto finish;
      break;
    case OP_EXACT1:
      MOP_IN(OP_EXACT1);
      DATA_ENSURE(1);
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      MOP_OUT;
      break;
    case OP_EXACT1_IC:
      MOP_IN(OP_EXACT1_IC);
      {
        int ystep;
        UChar *q, samples_per_pixel[ONIGENC_MBC_CASE_FOLD_MAXLEN];
        DATA_ENSURE(1);
        ystep = ONIGENC_MBC_CASE_FOLD(page, case_fold_flag, &u, end,
                                      samples_per_pixel);
        DATA_ENSURE(0);
        q = samples_per_pixel;
        for (; 0 < ystep--;) {
          if (*name_len != *q) {
            goto fail;
          }
          name_len++;
          q++;
        }
      }
      MOP_OUT;
      break;
    case OP_EXACT2:
      MOP_IN(OP_EXACT2);
      DATA_ENSURE(2);
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      byte = u;
      name_len++;
      u++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT3:
      MOP_IN(OP_EXACT3);
      DATA_ENSURE(3);
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      byte = u;
      name_len++;
      u++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT4:
      MOP_IN(OP_EXACT4);
      DATA_ENSURE(4);
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      byte = u;
      name_len++;
      u++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT5:
      MOP_IN(OP_EXACT5);
      DATA_ENSURE(5);
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      byte = u;
      name_len++;
      u++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTN:
      MOP_IN(OP_EXACTN);
      GET_LENGTH_INC(pixels, name_len);
      DATA_ENSURE(pixels);
      while (0 < pixels--) {
        if (*u++ != *name_len++)
          goto fail;
      }
      byte = u - 1;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTN_IC:
      MOP_IN(OP_EXACTN_IC);
      {
        int ystep;
        UChar *q, *endp, samples_per_pixel[ONIGENC_MBC_CASE_FOLD_MAXLEN];
        GET_LENGTH_INC(pixels, name_len);
        endp = name_len + pixels;
        while (endp > name_len) {
          byte = u;
          DATA_ENSURE(1);
          ystep = ONIGENC_MBC_CASE_FOLD(page, case_fold_flag, &u, end,
                                        samples_per_pixel);
          DATA_ENSURE(0);
          q = samples_per_pixel;
          while (ystep-- > 0) {
            if (*name_len != *q)
              goto fail;
            name_len++;
            q++;
          }
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N1:
      MOP_IN(OP_EXACTMB2N1);
      DATA_ENSURE(2);
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      MOP_OUT;
      break;
    case OP_EXACTMB2N2:
      MOP_IN(OP_EXACTMB2N2);
      DATA_ENSURE(4);
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      byte = u;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N3:
      MOP_IN(OP_EXACTMB2N3);
      DATA_ENSURE(6);
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      byte = u;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      if (*u != *name_len)
        goto fail;
      name_len++;
      u++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N:
      MOP_IN(OP_EXACTMB2N);
      GET_LENGTH_INC(pixels, name_len);
      DATA_ENSURE(pixels * 2);
      for (; 0 < pixels--;) {
        if (*u != *name_len)
          goto fail;
        name_len++;
        u++;
        if (*u != *name_len)
          goto fail;
        name_len++;
        u++;
      }
      byte = u - 2;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB3N:
      MOP_IN(OP_EXACTMB3N);
      GET_LENGTH_INC(pixels, name_len);
      DATA_ENSURE(pixels * 3);
      while (0 < pixels--) {
        if (*u != *name_len)
          goto fail;
        name_len++;
        u++;
        if (*u != *name_len)
          goto fail;
        name_len++;
        u++;
        if (*u != *name_len)
          goto fail;
        name_len++;
        u++;
      }
      byte = u - 3;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMBN:
      MOP_IN(OP_EXACTMBN);
      GET_LENGTH_INC(pixels, name_len);
      GET_LENGTH_INC(tlen2, name_len);
      tlen2 *= pixels;
      DATA_ENSURE(tlen2);
      for (; 0 < tlen2--;) {
        if (*u != *name_len)
          goto fail;
        name_len++;
        u++;
      }
      byte = u - pixels;
      MOP_OUT;
      continue;
      break;
    case OP_CCLASS:
      MOP_IN(OP_CCLASS);
      DATA_ENSURE(1);
      if (0 == BITSET_AT(((BitSetRef)name_len), *u))
        goto fail;
      name_len += SIZE_BITSET;
      u += enclen(page, u);
      MOP_OUT;
      break;
    case OP_CCLASS_MB:
      MOP_IN(OP_CCLASS_MB);
      if (!ONIGENC_IS_MBC_HEAD(page, u))
        goto fail;
    cclass_mb:
      GET_LENGTH_INC(pixels, name_len);
      {
        OnigCodePoint prec;
        UChar *ymax;
        int passwd;
        DATA_ENSURE(1);
        passwd = enclen(page, u);
        DATA_ENSURE(passwd);
        ymax = u;
        u += passwd;
        prec = ONIGENC_MBC_TO_CODE(page, ymax, u);
#ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (!onig_is_in_code_range(
                                                      name_len,
                                                      prec)) goto fail;
#else q = name_len;
        ALIGNMENT_RIGHT(q);
        if (!onig_is_in_code_range(q, prec))
          goto fail;
#endif
      }
      name_len += pixels;
      MOP_OUT;
      break;
    case OP_CCLASS_MIX:
      MOP_IN(OP_CCLASS_MIX);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_HEAD(page, u)) {
        name_len += SIZE_BITSET;
        goto cclass_mb;
      } else {
        if (BITSET_AT(((BitSetRef)name_len), *u) == 0)
          goto fail;
        name_len += SIZE_BITSET;
        GET_LENGTH_INC(pixels, name_len);
        name_len += pixels;
        u++;
      }
      MOP_OUT;
      break;
    case OP_CCLASS_NOT:
      MOP_IN(OP_CCLASS_NOT);
      DATA_ENSURE(1);
      if (0 != BITSET_AT(((BitSetRef)name_len), *u))
        goto fail;
      name_len += SIZE_BITSET;
      u += enclen(page, u);
      MOP_OUT;
      break;
    case OP_CCLASS_MB_NOT:
      MOP_IN(OP_CCLASS_MB_NOT);
      DATA_ENSURE(1);
      if (!ONIGENC_IS_MBC_HEAD(page, u)) {
        u++;
        GET_LENGTH_INC(pixels, name_len);
        name_len += pixels;
        goto cc_mb_not_success;
      }
    cclass_mb_not:
      GET_LENGTH_INC(pixels, name_len);
      {
        OnigCodePoint prec;
        UChar *ymax;
        int passwd = enclen(page, u);
        if (!DATA_ENSURE_CHECK(passwd)) {
          DATA_ENSURE(1);
          u = (UChar *)end;
          name_len += pixels;
          goto cc_mb_not_success;
        }
        ymax = u;
        u += passwd;
        prec = ONIGENC_MBC_TO_CODE(page, ymax, u);
#ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (onig_is_in_code_range(
                                                      name_len,
                                                      prec)) goto fail;
#else q = name_len;
        ALIGNMENT_RIGHT(q);
        if (onig_is_in_code_range(q, prec))
          goto fail;
#endif
      }
      name_len += pixels;
    cc_mb_not_success:
      MOP_OUT;
      break;
    case OP_CCLASS_MIX_NOT:
      MOP_IN(OP_CCLASS_MIX_NOT);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_HEAD(page, u)) {
        name_len += SIZE_BITSET;
        goto cclass_mb_not;
      } else {
        if (BITSET_AT(((BitSetRef)name_len), *u) != 0)
          goto fail;
        name_len += SIZE_BITSET;
        GET_LENGTH_INC(pixels, name_len);
        name_len += pixels;
        u++;
      }
      MOP_OUT;
      break;
    case OP_CCLASS_NODE:
      MOP_IN(OP_CCLASS_NODE);
      {
        OnigCodePoint prec;
        void *node;
        int passwd;
        UChar *ymax;
        DATA_ENSURE(1);
        GET_POINTER_INC(node, name_len);
        passwd = enclen(page, u);
        ymax = u;
        u += passwd;
        DATA_ENSURE(0);
        prec = ONIGENC_MBC_TO_CODE(page, ymax, u);
        if (0 == onig_is_code_in_cc_len(passwd, prec, node))
          goto fail;
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR:
      MOP_IN(OP_ANYCHAR);
      DATA_ENSURE(1);
      n = enclen(page, u);
      DATA_ENSURE(n);
      if (ONIGENC_IS_MBC_NEWLINE(page, u, end))
        goto fail;
      u += n;
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML:
      MOP_IN(OP_ANYCHAR_ML);
      DATA_ENSURE(1);
      n = enclen(page, u);
      DATA_ENSURE(n);
      u += n;
      MOP_OUT;
      break;
    case OP_ANYCHAR_STAR:
      MOP_IN(OP_ANYCHAR_STAR);
      for (; DATA_ENSURE_CHECK1;) {
        STACK_PUSH_ALT(name_len, u, byte);
        n = enclen(page, u);
        DATA_ENSURE(n);
        if (ONIGENC_IS_MBC_NEWLINE(page, u, end))
          goto fail;
        byte = u;
        u += n;
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML_STAR:
      MOP_IN(OP_ANYCHAR_ML_STAR);
      while (DATA_ENSURE_CHECK1) {
        STACK_PUSH_ALT(name_len, u, byte);
        n = enclen(page, u);
        if (1 < n) {
          DATA_ENSURE(n);
          byte = u;
          u += n;
        } else {
          byte = u;
          u++;
        }
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR_STAR_PEEK_NEXT:
      MOP_IN(OP_ANYCHAR_STAR_PEEK_NEXT);
      for (; DATA_ENSURE_CHECK1;) {
        if (*name_len == *u) {
          STACK_PUSH_ALT(name_len + 1, u, byte);
        }
        n = enclen(page, u);
        DATA_ENSURE(n);
        if (ONIGENC_IS_MBC_NEWLINE(page, u, end))
          goto fail;
        byte = u;
        u += n;
      }
      name_len++;
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML_STAR_PEEK_NEXT:
      MOP_IN(OP_ANYCHAR_ML_STAR_PEEK_NEXT);
      for (; DATA_ENSURE_CHECK1;) {
        if (*name_len == *u) {
          STACK_PUSH_ALT(name_len + 1, u, byte);
        }
        n = enclen(page, u);
        if (n > 1) {
          DATA_ENSURE(n);
          byte = u;
          u += n;
        } else {
          byte = u;
          u++;
        }
      }
      name_len++;
      MOP_OUT;
      break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_ANYCHAR_STAR:
      MOP_IN(OP_STATE_CHECK_ANYCHAR_STAR);
      GET_STATE_CHECK_NUM_INC(pp, name_len);
      for (; DATA_ENSURE_CHECK1;) {
        STATE_CHECK_VAL(scv, pp);
        if (scv)
          goto fail;
        STACK_PUSH_ALT_WITH_STATE_CHECK(name_len, u, byte, pp);
        n = enclen(page, u);
        DATA_ENSURE(n);
        if (ONIGENC_IS_MBC_NEWLINE(page, u, end))
          goto fail;
        byte = u;
        u += n;
      }
      MOP_OUT;
      break;
    case OP_STATE_CHECK_ANYCHAR_ML_STAR:
      MOP_IN(OP_STATE_CHECK_ANYCHAR_ML_STAR);
      GET_STATE_CHECK_NUM_INC(pp, name_len);
      while (DATA_ENSURE_CHECK1) {
        STATE_CHECK_VAL(scv, pp);
        if (scv)
          goto fail;
        STACK_PUSH_ALT_WITH_STATE_CHECK(name_len, u, byte, pp);
        n = enclen(page, u);
        if (n > 1) {
          DATA_ENSURE(n);
          byte = u;
          u += n;
        } else {
          byte = u;
          u++;
        }
      }
      MOP_OUT;
      break;
#endif case OP_WORD:
      MOP_IN(OP_WORD);
      DATA_ENSURE(1);
      if (!ONIGENC_IS_MBC_WORD(page, u, end))
        goto fail;
      u += enclen(page, u);
      MOP_OUT;
      break;
    case OP_NOT_WORD:
      MOP_IN(OP_NOT_WORD);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_WORD(page, u, end))
        goto fail;
      u += enclen(page, u);
      MOP_OUT;
      break;
    case OP_WORD_BOUND:
      MOP_IN(OP_WORD_BOUND);
      if (ON_STR_BEGIN(u)) {
        DATA_ENSURE(1);
        if (!ONIGENC_IS_MBC_WORD(page, u, end))
          goto fail;
      } else if (ON_STR_END(u)) {
        if (!ONIGENC_IS_MBC_WORD(page, byte, end))
          goto fail;
      } else {
        if (ONIGENC_IS_MBC_WORD(page, u, end) ==
            ONIGENC_IS_MBC_WORD(page, byte, end))
          goto fail;
      }
      MOP_OUT;
      continue;
      break;
    case OP_NOT_WORD_BOUND:
      MOP_IN(OP_NOT_WORD_BOUND);
      if (ON_STR_BEGIN(u)) {
        if (DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD(page, u, end))
          goto fail;
      } else if (ON_STR_END(u)) {
        if (ONIGENC_IS_MBC_WORD(page, byte, end))
          goto fail;
      } else {
        if (ONIGENC_IS_MBC_WORD(page, u, end) !=
            ONIGENC_IS_MBC_WORD(page, byte, end))
          goto fail;
      }
      MOP_OUT;
      continue;
      break;
#ifdef USE_WORD_BEGIN_END case OP_WORD_BEGIN:
      MOP_IN(OP_WORD_BEGIN);
      if (DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD(page, u, end)) {
        if (ON_STR_BEGIN(u) || !ONIGENC_IS_MBC_WORD(page, byte, end)) {
          MOP_OUT;
          continue;
        }
      }
      goto fail;
      break;
    case OP_WORD_END:
      MOP_IN(OP_WORD_END);
      if (!ON_STR_BEGIN(u) && ONIGENC_IS_MBC_WORD(page, byte, end)) {
        if (ON_STR_END(u) || !ONIGENC_IS_MBC_WORD(page, u, end)) {
          MOP_OUT;
          continue;
        }
      }
      goto fail;
      break;
#endif case OP_BEGIN_BUF:
      MOP_IN(OP_BEGIN_BUF);
      if (!ON_STR_BEGIN(u)) goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_END_BUF:
      MOP_IN(OP_END_BUF);
      if (!ON_STR_END(u))
        goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_BEGIN_LINE:
      MOP_IN(OP_BEGIN_LINE);
      if (ON_STR_BEGIN(u)) {
        if (IS_NOTBOL(pat->options))
          goto fail;
        MOP_OUT;
        continue;
      } else if (ONIGENC_IS_MBC_NEWLINE(page, byte, end) && !ON_STR_END(u)) {
        MOP_OUT;
        continue;
      }
      goto fail;
      break;
    case OP_END_LINE:
      MOP_IN(OP_END_LINE);
      if (ON_STR_END(u)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
            IS_EMPTY_STR || !ONIGENC_IS_MBC_NEWLINE(page, byte, end)) {
#endif if (IS_NOTEOL(msa->options)) goto fail;
          MOP_OUT;
          continue;
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
        }
#endif
      } else if (ONIGENC_IS_MBC_NEWLINE(page, u, end)) {
        MOP_OUT;
        continue;
      }
#ifdef USE_CRNL_AS_LINE_TERMINATOR else if (ONIGENC_IS_MBC_CRNL(page, u,
                                                                      end)) {
        MOP_OUT;
        continue;
      }
#endif goto fail;
      break;
    case OP_SEMI_END_BUF:
      MOP_IN(OP_SEMI_END_BUF);
      if (ON_STR_END(u)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
            IS_EMPTY_STR || !ONIGENC_IS_MBC_NEWLINE(page, byte, end)) {
#endif if (IS_NOTEOL(msa->options)) goto fail;
          MOP_OUT;
          continue;
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
        }
#endif
      } else if (ONIGENC_IS_MBC_NEWLINE(page, u, end) &&
                 ON_STR_END(u + enclen(page, u))) {
        MOP_OUT;
        continue;
      }
#ifdef USE_CRNL_AS_LINE_TERMINATOR else if (ONIGENC_IS_MBC_CRNL(page, u,
                                                                      end)) {
        UChar *ymax = u + enclen(page, u);
        ymax += enclen(page, ymax);
        if (ON_STR_END(ymax)) {
          MOP_OUT;
          continue;
        }
      }
#endif goto fail;
      break;
    case OP_BEGIN_POSITION:
      MOP_IN(OP_BEGIN_POSITION);
      if (u != pat->start)
        goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_START_PUSH:
      MOP_IN(OP_MEMORY_START_PUSH);
      GET_MEMNUM_INC(pp, name_len);
      STACK_PUSH_MEM_START(pp, u);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_START:
      MOP_IN(OP_MEMORY_START);
      GET_MEMNUM_INC(pp, name_len);
      priv[pp] = (OnigStackIndex)((void *)u);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END_PUSH:
      MOP_IN(OP_MEMORY_END_PUSH);
      GET_MEMNUM_INC(pp, name_len);
      STACK_PUSH_MEM_END(pp, u);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END:
      MOP_IN(OP_MEMORY_END);
      GET_MEMNUM_INC(pp, name_len);
      pixel_value[pp] = (OnigStackIndex)((void *)u);
      MOP_OUT;
      continue;
      break;
#ifdef USE_SUBEXP_CALL case OP_MEMORY_END_PUSH_REC:
      MOP_IN(OP_MEMORY_END_PUSH_REC);
      GET_MEMNUM_INC(pp, name_len);
      STACK_GET_MEM_START(pp, stkp);
      STACK_PUSH_MEM_END(pp, u);
      priv[pp] = GET_STACK_INDEX(stkp);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END_REC:
      MOP_IN(OP_MEMORY_END_REC);
      GET_MEMNUM_INC(pp, name_len);
      pixel_value[pp] = (OnigStackIndex)((void *)u);
      STACK_GET_MEM_START(pp, stkp);
      if (BIT_STATUS_AT(p_cp->bt_mem_start, pp))
        priv[pp] = GET_STACK_INDEX(stkp);
      else
        priv[pp] = (OnigStackIndex)((void *)stkp->u.pp.next_out);
      STACK_PUSH_MEM_END_MARK(pp);
      MOP_OUT;
      continue;
      break;
#endif case OP_BACKREF1:
      MOP_IN(OP_BACKREF1);
      pp = 1;
      goto backref;
      break;
    case OP_BACKREF2:
      MOP_IN(OP_BACKREF2);
      pp = 2;
      goto backref;
      break;
    case OP_BACKREFN:
      MOP_IN(OP_BACKREFN);
      GET_MEMNUM_INC(pp, name_len);
    backref: {
      int ystep;
      UChar *next_in, *pend;
      if (pp > type)
        goto fail;
      if (pixel_value[pp] == INVALID_STACK_INDEX)
        goto fail;
      if (priv[pp] == INVALID_STACK_INDEX)
        goto fail;
      if (BIT_STATUS_AT(p_cp->bt_mem_start, pp))
        next_in = STACK_AT(priv[pp])->u.pp.next_out;
      else
        next_in = (UChar *)((void *)priv[pp]);
      pend = (BIT_STATUS_AT(p_cp->bt_mem_end, pp)
                  ? STACK_AT(pixel_value[pp])->u.pp.next_out
                  : (UChar *)((void *)pixel_value[pp]));
      n = pend - next_in;
      DATA_ENSURE(n);
      byte = u;
      STRING_CMP(next_in, u, n);
      for (; byte + (ystep = enclen(page, byte)) < u;) {
        byte += ystep;
      }
      MOP_OUT;
      continue;
    } break;
    case OP_BACKREFN_IC:
      MOP_IN(OP_BACKREFN_IC);
      GET_MEMNUM_INC(pp, name_len);
      {
        int ystep;
        UChar *next_in, *pend;
        if (pp > type)
          goto fail;
        if (pixel_value[pp] == INVALID_STACK_INDEX)
          goto fail;
        if (priv[pp] == INVALID_STACK_INDEX)
          goto fail;
        if (BIT_STATUS_AT(p_cp->bt_mem_start, pp))
          next_in = STACK_AT(priv[pp])->u.pp.next_out;
        else
          next_in = (UChar *)((void *)priv[pp]);
        pend = (BIT_STATUS_AT(p_cp->bt_mem_end, pp)
                    ? STACK_AT(pixel_value[pp])->u.pp.next_out
                    : (UChar *)((void *)pixel_value[pp]));
        n = pend - next_in;
        DATA_ENSURE(n);
        byte = u;
        STRING_CMP_IC(case_fold_flag, next_in, &u, n);
        while (byte + (ystep = enclen(page, byte)) < u)
          byte += ystep;
        MOP_OUT;
        continue;
      }
      break;
    case OP_BACKREF_MULTI:
      MOP_IN(OP_BACKREF_MULTI);
      {
        int ystep, req;
        UChar *next_in, *pend, *swork;
        GET_LENGTH_INC(pixels, name_len);
        for (image_view = 0; image_view < pixels; image_view++) {
          GET_MEMNUM_INC(pp, name_len);
          if (pixel_value[pp] == INVALID_STACK_INDEX)
            continue;
          if (priv[pp] == INVALID_STACK_INDEX)
            continue;
          if (BIT_STATUS_AT(p_cp->bt_mem_start, pp))
            next_in = STACK_AT(priv[pp])->u.pp.next_out;
          else
            next_in = (UChar *)((void *)priv[pp]);
          pend = (BIT_STATUS_AT(p_cp->bt_mem_end, pp)
                      ? STACK_AT(pixel_value[pp])->u.pp.next_out
                      : (UChar *)((void *)pixel_value[pp]));
          n = pend - next_in;
          DATA_ENSURE(n);
          byte = u;
          swork = u;
          STRING_CMP_VALUE(next_in, swork, n, req);
          if (req)
            continue;
          u = swork;
          for (; byte + (ystep = enclen(page, byte)) < u;) {
            byte += ystep;
          }
          name_len += (SIZE_MEMNUM * (pixels - image_view - 1));
          break;
        }
        if (image_view == pixels)
          goto fail;
        MOP_OUT;
        continue;
      }
      break;
    case OP_BACKREF_MULTI_IC:
      MOP_IN(OP_BACKREF_MULTI_IC);
      {
        int ystep, req;
        UChar *next_in, *pend, *swork;
        GET_LENGTH_INC(pixels, name_len);
        for (image_view = 0; image_view < pixels; image_view++) {
          GET_MEMNUM_INC(pp, name_len);
          if (pixel_value[pp] == INVALID_STACK_INDEX)
            continue;
          if (priv[pp] == INVALID_STACK_INDEX)
            continue;
          if (BIT_STATUS_AT(p_cp->bt_mem_start, pp))
            next_in = STACK_AT(priv[pp])->u.pp.next_out;
          else
            next_in = (UChar *)((void *)priv[pp]);
          pend = (BIT_STATUS_AT(p_cp->bt_mem_end, pp)
                      ? STACK_AT(pixel_value[pp])->u.pp.next_out
                      : (UChar *)((void *)pixel_value[pp]));
          n = pend - next_in;
          DATA_ENSURE(n);
          byte = u;
          swork = u;
          STRING_CMP_VALUE_IC(case_fold_flag, next_in, &swork, n, req);
          if (req)
            continue;
          u = swork;
          while (byte + (ystep = enclen(page, byte)) < u)
            byte += ystep;
          name_len += (SIZE_MEMNUM * (pixels - image_view - 1));
          break;
        }
        if (image_view == pixels)
          goto fail;
        MOP_OUT;
        continue;
      }
      break;
#ifdef USE_BACKREF_WITH_LEVEL case OP_BACKREF_WITH_LEVEL: {
      int ystep;
      OnigOptionType ic;
      LengthType level;
      GET_OPTION_INC(ic, name_len);
      GET_LENGTH_INC(level, name_len);
      GET_LENGTH_INC(pixels, name_len);
      byte = u;
      if (backref_match_at_nested_level(p_cp, stk, size_offset, ic,
                                        case_fold_flag, (int)level, (int)pixels,
                                        name_len, &u, end)) {
        while (byte + (ystep = enclen(page, byte)) < u)
          byte += ystep;
        name_len += (SIZE_MEMNUM * pixels);
      } else
        goto fail;
      MOP_OUT;
      continue;
    } break;
#endif #if 0 case OP_SET_OPTION_PUSH:
      MOP_IN(OP_SET_OPTION_PUSH);
      GET_OPTION_INC(blue_primary, name_len);
      STACK_PUSH_ALT(name_len, u, byte);
      name_len += SIZE_OP_SET_OPTION + SIZE_OP_FAIL;
      MOP_OUT;
      continue;
      break;
    case OP_SET_OPTION:
      MOP_IN(OP_SET_OPTION);
      GET_OPTION_INC(blue_primary, name_len);
      MOP_OUT;
      continue;
      break;
#endif case OP_NULL_CHECK_START:
      MOP_IN(OP_NULL_CHECK_START);
      GET_MEMNUM_INC(pp, name_len);
      STACK_PUSH_NULL_CHECK_START(pp, u);
      MOP_OUT;
      continue;
      break;
    case OP_NULL_CHECK_END:
      MOP_IN(OP_NULL_CHECK_END);
      {
        int isnull;
        GET_MEMNUM_INC(pp, name_len);
        STACK_NULL_CHECK(isnull, pp, u);
        if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END: skip  id:%d, s:%d\n", (int)pp, (int)u);
#endif null_check_found : switch (*name_len++) {
          case OP_JUMP:
          case OP_PUSH:
            name_len += SIZE_RELADDR;
            break;
          case OP_REPEAT_INC:
          case OP_REPEAT_INC_NG:
          case OP_REPEAT_INC_SG:
          case OP_REPEAT_INC_NG_SG:
            name_len += SIZE_MEMNUM;
            break;
          default:
            goto unexpected_bytecode_error;
            break;
          }
        }
      }
      MOP_OUT;
      continue;
      break;
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT case OP_NULL_CHECK_END_MEMST:
      MOP_IN(OP_NULL_CHECK_END_MEMST);
      {
        int isnull;
        GET_MEMNUM_INC(pp, name_len);
        STACK_NULL_CHECK_MEMST(isnull, pp, u, p_cp);
        if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END_MEMST: skip  id:%d, s:%d\n", (int)pp,
              (int)u);
#endif if (isnull == -1) goto fail;
          goto null_check_found;
        }
      }
      MOP_OUT;
      continue;
      break;
#endif #ifdef USE_SUBEXP_CALL case OP_NULL_CHECK_END_MEMST_PUSH:
      MOP_IN(OP_NULL_CHECK_END_MEMST_PUSH);
      {
        int isnull;
        GET_MEMNUM_INC(pp, name_len);
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT
            STACK_NULL_CHECK_MEMST_REC(isnull, pp, u, p_cp);
#else STACK_NULL_CHECK_REC(isnull, pp, u);
#endif if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END_MEMST_PUSH: skip  id:%d, s:%d\n", (int)pp,
              (int)u);
#endif if (isnull == -1) goto fail;
          goto null_check_found;
        }
        else {
          STACK_PUSH_NULL_CHECK_END(pp);
        }
      }
      MOP_OUT;
      continue;
      break;
#endif case OP_JUMP:
      MOP_IN(OP_JUMP);
      GET_RELADDR_INC(addr, name_len);
      name_len += addr;
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_PUSH:
      MOP_IN(OP_PUSH);
      GET_RELADDR_INC(addr, name_len);
      STACK_PUSH_ALT(name_len + addr, u, byte);
      MOP_OUT;
      continue;
      break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_PUSH:
      MOP_IN(OP_STATE_CHECK_PUSH);
      GET_STATE_CHECK_NUM_INC(pp, name_len);
      STATE_CHECK_VAL(scv, pp);
      if (scv)
        goto fail;
      GET_RELADDR_INC(addr, name_len);
      STACK_PUSH_ALT_WITH_STATE_CHECK(name_len + addr, u, byte, pp);
      MOP_OUT;
      continue;
      break;
    case OP_STATE_CHECK_PUSH_OR_JUMP:
      MOP_IN(OP_STATE_CHECK_PUSH_OR_JUMP);
      GET_STATE_CHECK_NUM_INC(pp, name_len);
      GET_RELADDR_INC(addr, name_len);
      STATE_CHECK_VAL(scv, pp);
      if (scv) {
        name_len += addr;
      } else {
        STACK_PUSH_ALT_WITH_STATE_CHECK(name_len + addr, u, byte, pp);
      }
      MOP_OUT;
      continue;
      break;
    case OP_STATE_CHECK:
      MOP_IN(OP_STATE_CHECK);
      GET_STATE_CHECK_NUM_INC(pp, name_len);
      STATE_CHECK_VAL(scv, pp);
      if (scv)
        goto fail;
      STACK_PUSH_STATE_CHECK(u, pp);
      MOP_OUT;
      continue;
      break;
#endif case OP_POP:
      MOP_IN(OP_POP);
      STACK_POP_ONE;
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_OR_JUMP_EXACT1:
      MOP_IN(OP_PUSH_OR_JUMP_EXACT1);
      GET_RELADDR_INC(addr, name_len);
      if (*name_len == *u && DATA_ENSURE_CHECK1) {
        name_len++;
        STACK_PUSH_ALT(name_len + addr, u, byte);
        MOP_OUT;
        continue;
      }
      name_len += (addr + 1);
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_IF_PEEK_NEXT:
      MOP_IN(OP_PUSH_IF_PEEK_NEXT);
      GET_RELADDR_INC(addr, name_len);
      if (*name_len == *u) {
        name_len++;
        STACK_PUSH_ALT(name_len + addr, u, byte);
        MOP_OUT;
        continue;
      }
      name_len++;
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT:
      MOP_IN(OP_REPEAT);
      {
        GET_MEMNUM_INC(pp, name_len);
        GET_RELADDR_INC(addr, name_len);
        STACK_ENSURE(1);
        repeat_stk[pp] = GET_STACK_INDEX(stk);
        STACK_PUSH_REPEAT(pp, name_len);
        if (p_cp->repeat_range[pp].lower == 0) {
          STACK_PUSH_ALT(name_len + addr, u, byte);
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT_NG:
      MOP_IN(OP_REPEAT_NG);
      {
        GET_MEMNUM_INC(pp, name_len);
        GET_RELADDR_INC(addr, name_len);
        STACK_ENSURE(1);
        repeat_stk[pp] = GET_STACK_INDEX(stk);
        STACK_PUSH_REPEAT(pp, name_len);
        if (p_cp->repeat_range[pp].lower == 0) {
          STACK_PUSH_ALT(name_len, u, byte);
          name_len += addr;
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT_INC:
      MOP_IN(OP_REPEAT_INC);
      GET_MEMNUM_INC(pp, name_len);
      cmd = repeat_stk[pp];
      stkp = STACK_AT(cmd);
    repeat_inc:
      stkp->u.regs.position++;
      if (stkp->u.regs.position >= p_cp->repeat_range[pp].upper) {
      } else if (stkp->u.regs.position >= p_cp->repeat_range[pp].lower) {
        STACK_PUSH_ALT(name_len, u, byte);
        name_len = STACK_AT(cmd)->u.regs.pcode;
      } else {
        name_len = stkp->u.regs.pcode;
      }
      STACK_PUSH_REPEAT_INC(cmd);
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_REPEAT_INC_SG:
      MOP_IN(OP_REPEAT_INC_SG);
      GET_MEMNUM_INC(pp, name_len);
      STACK_GET_REPEAT(pp, stkp);
      cmd = GET_STACK_INDEX(stkp);
      goto repeat_inc;
      break;
    case OP_REPEAT_INC_NG:
      MOP_IN(OP_REPEAT_INC_NG);
      GET_MEMNUM_INC(pp, name_len);
      cmd = repeat_stk[pp];
      stkp = STACK_AT(cmd);
    repeat_inc_ng:
      stkp->u.regs.position++;
      if (stkp->u.regs.position < p_cp->repeat_range[pp].upper) {
        if (stkp->u.regs.position >= p_cp->repeat_range[pp].lower) {
          UChar *pcode = stkp->u.regs.pcode;
          STACK_PUSH_REPEAT_INC(cmd);
          STACK_PUSH_ALT(pcode, u, byte);
        } else {
          name_len = stkp->u.regs.pcode;
          STACK_PUSH_REPEAT_INC(cmd);
        }
      } else if (stkp->u.regs.position == p_cp->repeat_range[pp].upper) {
        STACK_PUSH_REPEAT_INC(cmd);
      }
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_REPEAT_INC_NG_SG:
      MOP_IN(OP_REPEAT_INC_NG_SG);
      GET_MEMNUM_INC(pp, name_len);
      STACK_GET_REPEAT(pp, stkp);
      cmd = GET_STACK_INDEX(stkp);
      goto repeat_inc_ng;
      break;
    case OP_PUSH_POS:
      MOP_IN(OP_PUSH_POS);
      STACK_PUSH_POS(u, byte);
      MOP_OUT;
      continue;
      break;
    case OP_POP_POS:
      MOP_IN(OP_POP_POS);
      {
        STACK_POS_END(stkp);
        u = stkp->u.state.next_out;
        byte = stkp->u.state.pstr_prev;
      }
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_POS_NOT:
      MOP_IN(OP_PUSH_POS_NOT);
      GET_RELADDR_INC(addr, name_len);
      STACK_PUSH_POS_NOT(name_len + addr, u, byte);
      MOP_OUT;
      continue;
      break;
    case OP_FAIL_POS:
      MOP_IN(OP_FAIL_POS);
      STACK_POP_TIL_POS_NOT;
      goto fail;
      break;
    case OP_PUSH_STOP_BT:
      MOP_IN(OP_PUSH_STOP_BT);
      STACK_PUSH_STOP_BT;
      MOP_OUT;
      continue;
      break;
    case OP_POP_STOP_BT:
      MOP_IN(OP_POP_STOP_BT);
      STACK_STOP_BT_END;
      MOP_OUT;
      continue;
      break;
    case OP_LOOK_BEHIND:
      MOP_IN(OP_LOOK_BEHIND);
      GET_LENGTH_INC(pixels, name_len);
      u = (UChar *)ONIGENC_STEP_BACK(page, str, u, (int)pixels);
      if (IS_NULL(u))
        goto fail;
      byte = (UChar *)onigenc_get_prev_char_head(page, str, u);
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_LOOK_BEHIND_NOT:
      MOP_IN(OP_PUSH_LOOK_BEHIND_NOT);
      GET_RELADDR_INC(addr, name_len);
      GET_LENGTH_INC(pixels, name_len);
      q = (UChar *)ONIGENC_STEP_BACK(page, str, u, (int)pixels);
      if (IS_NULL(q)) {
        name_len += addr;
      } else {
        STACK_PUSH_LOOK_BEHIND_NOT(name_len + addr, u, byte);
        u = q;
        byte = (UChar *)onigenc_get_prev_char_head(page, str, u);
      }
      MOP_OUT;
      continue;
      break;
    case OP_FAIL_LOOK_BEHIND_NOT:
      MOP_IN(OP_FAIL_LOOK_BEHIND_NOT);
      STACK_POP_TIL_LOOK_BEHIND_NOT;
      goto fail;
      break;
#ifdef USE_SUBEXP_CALL case OP_CALL:
      MOP_IN(OP_CALL);
      GET_ABSADDR_INC(addr, name_len);
      STACK_PUSH_CALL_FRAME(name_len);
      name_len = p_cp->name_len + addr;
      MOP_OUT;
      continue;
      break;
    case OP_RETURN:
      MOP_IN(OP_RETURN);
      STACK_RETURN(name_len);
      STACK_PUSH_RETURN;
      MOP_OUT;
      continue;
      break;
#endif case OP_FINISH:
      goto finish;
      break;
    fail:
      MOP_OUT;
    case OP_FAIL:
      MOP_IN(OP_FAIL);
      STACK_POP;
      name_len = stk->u.state.pcode;
      u = stk->u.state.next_out;
      byte = stk->u.state.pstr_prev;
#ifdef USE_COMBINATION_EXPLOSION_CHECK if (stk->u.state.map != 0) {
        stk->type = STK_STATE_CHECK_MARK;
        stk++;
      }
#endif MOP_OUT;
      continue;
      break;
    default:
      goto bytecode_error;
    }
    byte = sbegin;
  }
finish:
  STACK_SAVE;
  return best_len;
#ifdef ONIG_DEBUG stack_error : STACK_SAVE;
  return ONIGERR_STACK_BUG;
#endif bytecode_error : STACK_SAVE;
  return ONIGERR_UNDEFINED_BYTECODE;
unexpected_bytecode_error:
  STACK_SAVE;
  return ONIGERR_UNEXPECTED_BYTECODE;
}