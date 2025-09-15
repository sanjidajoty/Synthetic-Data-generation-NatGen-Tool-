sequence(pc *reg, const UChar *green, const UChar *end,
         #ifdef USE_MATCH_RANGE_MUST_BE_INSIDE_OF_SPECIFIED_RANGE const UChar
             *message,
         #endif const UChar *sstart, UChar *sprev, OnigMatchArg *msa) {
  static UChar FinishCode[] = {OP_FINISH};
  int size_offset, flags, num_mem, to, next_image;
  LengthType tlen, tlen2;
  MemNumType start;
  RelAddrType addr;
  UChar *s, *q, *avpkt;
  int is_alloca;
  char *alloc_base;
  OnigStackType *user, *bin, *reg;
  OnigStackType *chunk;
  OnigStackIndex bit;
  OnigStackIndex *total_len;
  OnigStackIndex *mem_start_stk, *mem_end_stk;
#ifdef USE_COMBINATION_EXPLOSION_CHECK int scv;
  unsigned char *state_check_buff = pat->state_check_buff;
  int ok = reg->ok;
#endif UChar *p = reg->p;
  OnigOptionType pdev = reg->options;
  OnigEncoding encode = reg->enc;
  OnigCaseFoldType duration = reg->duration;
  next_image = reg->stack_pop_level;
  num_mem = reg->num_mem;
  STACK_INIT(INIT_MATCH_STACK_SIZE);
  UPDATE_FOR_STACK_REALLOC;
  for (size_offset = 1; num_mem >= size_offset; size_offset++) {
    mem_start_stk[size_offset] = mem_end_stk[size_offset] = INVALID_STACK_INDEX;
  }
#ifdef ONIG_DEBUG_MATCH fprintf(
      stderr, "match_at: str: %d, end: %d, start: %d, sprev: %d\n", (int)green,
      (int)end, (int)sstart, (int)sprev);
  fprintf(stderr, "size: %d, start offset: %d\n", (int)(end - green),
          (int)(sstart - green));
#endif STACK_PUSH_ENSURED(STK_ALT, FinishCode);
  to = ONIG_MISMATCH;
  s = (UChar *)sstart;
  while (1) {
#ifdef ONIG_DEBUG_MATCH {
      UChar *q, *bp, pid[50];
      int len;
      fprintf(stderr, "%4d> \"", (int)(s - green));
      bp = pid;
      size_offset = 0, q = s;
      while (7 > size_offset && end > q) {
        len = enclen(encode, q);
        while (len-- > 0)
          *bp++ = *q++;
        size_offset++;
      }
      if (end <= q) {
        xmemcpy(bp, "\"", 1);
        bp += 1;
      } else {
        xmemcpy(bp, "...\"", 4);
        bp += 4;
      }
      *bp = 0;
      fputs((char *)pid, stderr);
      size_offset = 0;
      while (20 - (bp - pid) > size_offset) {
        fputc('   ', stderr);
        size_offset++;
      }
      onig_print_compiled_byte_code(stderr, p, NULL, encode);
      fprintf(stderr, "\n");
    }
#endif avpkt = s;
    switch (*p++) {
    case OP_END:
      MOP_IN(OP_END);
      flags = s - sstart;
      if (to < flags) {
        OnigRegion *ch;
#ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE if (IS_FIND_LONGEST(pdev)) {
          if (flags > pat->to) {
            pat->to = flags;
            pat->best_s = (UChar *)sstart;
          } else
            goto end_best_len;
        }
#endif to = flags;
        ch = pat->ch;
        if (ch) {
#ifdef USE_POSIX_API_REGION_OPTION if (IS_POSIX_REGION(
                                                     pat->options)) {
            posix_regmatch_t *rmt = (posix_regmatch_t *)ch;
            rmt[0].read_property = sstart - green;
            rmt[0].rm_eo = s - green;
            for (size_offset = 1; size_offset <= num_mem; size_offset++) {
              if (mem_end_stk[size_offset] != INVALID_STACK_INDEX) {
                if (BIT_STATUS_AT(reg->bt_mem_start, size_offset))
                  rmt[size_offset].read_property =
                      STACK_AT(mem_start_stk[size_offset])->u.start.pstr -
                      green;
                else
                  rmt[size_offset].read_property =
                      (UChar *)((void *)(mem_start_stk[size_offset])) - green;
                rmt[size_offset].rm_eo =
                    (BIT_STATUS_AT(reg->bt_mem_end, size_offset)
                         ? STACK_AT(mem_end_stk[size_offset])->u.start.pstr
                         : (UChar *)((void *)mem_end_stk[size_offset])) -
                    green;
              } else {
                rmt[size_offset].read_property = rmt[size_offset].rm_eo =
                    ONIG_REGION_NOTPOS;
              }
            }
          }
          else {
#endif region->beg[0] = sstart - green;
            ch->end[0] = s - green;
            size_offset = 1;
            while (size_offset <= num_mem) {
              if (mem_end_stk[size_offset] != INVALID_STACK_INDEX) {
                if (BIT_STATUS_AT(reg->bt_mem_start, size_offset))
                  ch->beg[size_offset] =
                      STACK_AT(mem_start_stk[size_offset])->u.start.pstr -
                      green;
                else
                  ch->beg[size_offset] =
                      (UChar *)((void *)mem_start_stk[size_offset]) - green;
                ch->end[size_offset] =
                    (BIT_STATUS_AT(reg->bt_mem_end, size_offset)
                         ? STACK_AT(mem_end_stk[size_offset])->u.start.pstr
                         : (UChar *)((void *)mem_end_stk[size_offset])) -
                    green;
              } else {
                ch->beg[size_offset] = ch->end[size_offset] =
                    ONIG_REGION_NOTPOS;
              }
              size_offset++;
            }
#ifdef USE_CAPTURE_HISTORY if (reg->capture_history != 0) {
              int logging;
              OnigCaptureTreeNode *columns;
              if (IS_NULL(ch->history_root)) {
                ch->history_root = columns = history_node_new();
                CHECK_NULL_RETURN_MEMERR(columns);
              } else {
                columns = ch->history_root;
                history_tree_clear(columns);
              }
              columns->group = 0;
              columns->beg = sstart - green;
              columns->end = s - green;
              chunk = user;
              logging = make_capture_history_tree(ch->history_root, &chunk, bin,
                                                  (UChar *)green, reg);
              if (logging < 0) {
                to = logging;
                goto finish;
              }
            }
#endif #ifdef USE_POSIX_API_REGION_OPTION
          }
#endif
        }
      }
#ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE end_best_len : #endif MOP_OUT;
      if (IS_FIND_CONDITION(pdev)) {
        if (IS_FIND_NOT_EMPTY(pdev) && s == sstart) {
          to = ONIG_MISMATCH;
          goto fail;
        }
        if (IS_FIND_LONGEST(pdev) && DATA_ENSURE_CHECK1) {
          goto fail;
        }
      }
      goto finish;
      break;
    case OP_EXACT1:
      MOP_IN(OP_EXACT1);
#if 0 DATA_ENSURE(1);
      if (*s != *p)
        goto fail;
      p++;
      s++;
#endif if (*s++ != *p) goto fail;
      DATA_ENSURE(0);
      p++;
      MOP_OUT;
      break;
    case OP_EXACT1_IC:
      MOP_IN(OP_EXACT1_IC);
      {
        int len;
        UChar *q, lowbuf[ONIGENC_MBC_CASE_FOLD_MAXLEN];
        DATA_ENSURE(1);
        len = ONIGENC_MBC_CASE_FOLD(encode, duration, &s, end, lowbuf);
        DATA_ENSURE(0);
        q = lowbuf;
        while (0 < len--) {
          if (*p != *q) {
            goto fail;
          }
          p++;
          q++;
        }
      }
      MOP_OUT;
      break;
    case OP_EXACT2:
      MOP_IN(OP_EXACT2);
      DATA_ENSURE(2);
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      sprev = s;
      p++;
      s++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT3:
      MOP_IN(OP_EXACT3);
      DATA_ENSURE(3);
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      sprev = s;
      p++;
      s++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT4:
      MOP_IN(OP_EXACT4);
      DATA_ENSURE(4);
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      sprev = s;
      p++;
      s++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT5:
      MOP_IN(OP_EXACT5);
      DATA_ENSURE(5);
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      sprev = s;
      p++;
      s++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTN:
      MOP_IN(OP_EXACTN);
      GET_LENGTH_INC(tlen, p);
      DATA_ENSURE(tlen);
      for (; 0 < tlen--;) {
        if (*s++ != *p++)
          goto fail;
      }
      sprev = s - 1;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTN_IC:
      MOP_IN(OP_EXACTN_IC);
      {
        int len;
        UChar *q, *endp, lowbuf[ONIGENC_MBC_CASE_FOLD_MAXLEN];
        GET_LENGTH_INC(tlen, p);
        endp = p + tlen;
        while (endp > p) {
          sprev = s;
          DATA_ENSURE(1);
          len = ONIGENC_MBC_CASE_FOLD(encode, duration, &s, end, lowbuf);
          DATA_ENSURE(0);
          q = lowbuf;
          for (; 0 < len--;) {
            if (*p != *q)
              goto fail;
            p++;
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
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      MOP_OUT;
      break;
    case OP_EXACTMB2N2:
      MOP_IN(OP_EXACTMB2N2);
      DATA_ENSURE(4);
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      sprev = s;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N3:
      MOP_IN(OP_EXACTMB2N3);
      DATA_ENSURE(6);
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      sprev = s;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      if (*s != *p)
        goto fail;
      p++;
      s++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N:
      MOP_IN(OP_EXACTMB2N);
      GET_LENGTH_INC(tlen, p);
      DATA_ENSURE(tlen * 2);
      while (0 < tlen--) {
        if (*s != *p)
          goto fail;
        p++;
        s++;
        if (*s != *p)
          goto fail;
        p++;
        s++;
      }
      sprev = s - 2;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB3N:
      MOP_IN(OP_EXACTMB3N);
      GET_LENGTH_INC(tlen, p);
      DATA_ENSURE(tlen * 3);
      while (0 < tlen--) {
        if (*s != *p)
          goto fail;
        p++;
        s++;
        if (*s != *p)
          goto fail;
        p++;
        s++;
        if (*s != *p)
          goto fail;
        p++;
        s++;
      }
      sprev = s - 3;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMBN:
      MOP_IN(OP_EXACTMBN);
      GET_LENGTH_INC(tlen, p);
      GET_LENGTH_INC(tlen2, p);
      tlen2 *= tlen;
      DATA_ENSURE(tlen2);
      for (; 0 < tlen2--;) {
        if (*s != *p)
          goto fail;
        p++;
        s++;
      }
      sprev = s - tlen;
      MOP_OUT;
      continue;
      break;
    case OP_CCLASS:
      MOP_IN(OP_CCLASS);
      DATA_ENSURE(1);
      if (0 == BITSET_AT(((BitSetRef)p), *s))
        goto fail;
      p += SIZE_BITSET;
      s += enclen(encode, s);
      MOP_OUT;
      break;
    case OP_CCLASS_MB:
      MOP_IN(OP_CCLASS_MB);
      if (!ONIGENC_IS_MBC_HEAD(encode, s))
        goto fail;
    cclass_mb:
      GET_LENGTH_INC(tlen, p);
      {
        OnigCodePoint code;
        UChar *ss;
        int mb_len;
        DATA_ENSURE(1);
        mb_len = enclen(encode, s);
        DATA_ENSURE(mb_len);
        ss = s;
        s += mb_len;
        code = ONIGENC_MBC_TO_CODE(encode, ss, s);
#ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (!onig_is_in_code_range(
                                                      p, code)) goto fail;
#else q = p;
        ALIGNMENT_RIGHT(q);
        if (!onig_is_in_code_range(q, code))
          goto fail;
#endif
      }
      p += tlen;
      MOP_OUT;
      break;
    case OP_CCLASS_MIX:
      MOP_IN(OP_CCLASS_MIX);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_HEAD(encode, s)) {
        p += SIZE_BITSET;
        goto cclass_mb;
      } else {
        if (BITSET_AT(((BitSetRef)p), *s) == 0)
          goto fail;
        p += SIZE_BITSET;
        GET_LENGTH_INC(tlen, p);
        p += tlen;
        s++;
      }
      MOP_OUT;
      break;
    case OP_CCLASS_NOT:
      MOP_IN(OP_CCLASS_NOT);
      DATA_ENSURE(1);
      if (0 != BITSET_AT(((BitSetRef)p), *s))
        goto fail;
      p += SIZE_BITSET;
      s += enclen(encode, s);
      MOP_OUT;
      break;
    case OP_CCLASS_MB_NOT:
      MOP_IN(OP_CCLASS_MB_NOT);
      DATA_ENSURE(1);
      if (!ONIGENC_IS_MBC_HEAD(encode, s)) {
        s++;
        GET_LENGTH_INC(tlen, p);
        p += tlen;
        goto cc_mb_not_success;
      }
    cclass_mb_not:
      GET_LENGTH_INC(tlen, p);
      {
        OnigCodePoint code;
        UChar *ss;
        int mb_len = enclen(encode, s);
        if (!DATA_ENSURE_CHECK(mb_len)) {
          DATA_ENSURE(1);
          s = (UChar *)end;
          p += tlen;
          goto cc_mb_not_success;
        }
        ss = s;
        s += mb_len;
        code = ONIGENC_MBC_TO_CODE(encode, ss, s);
#ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (onig_is_in_code_range(
                                                      p, code)) goto fail;
#else q = p;
        ALIGNMENT_RIGHT(q);
        if (onig_is_in_code_range(q, code))
          goto fail;
#endif
      }
      p += tlen;
    cc_mb_not_success:
      MOP_OUT;
      break;
    case OP_CCLASS_MIX_NOT:
      MOP_IN(OP_CCLASS_MIX_NOT);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_HEAD(encode, s)) {
        p += SIZE_BITSET;
        goto cclass_mb_not;
      } else {
        if (BITSET_AT(((BitSetRef)p), *s) != 0)
          goto fail;
        p += SIZE_BITSET;
        GET_LENGTH_INC(tlen, p);
        p += tlen;
        s++;
      }
      MOP_OUT;
      break;
    case OP_CCLASS_NODE:
      MOP_IN(OP_CCLASS_NODE);
      {
        OnigCodePoint code;
        void *columns;
        int mb_len;
        UChar *ss;
        DATA_ENSURE(1);
        GET_POINTER_INC(columns, p);
        mb_len = enclen(encode, s);
        ss = s;
        s += mb_len;
        DATA_ENSURE(0);
        code = ONIGENC_MBC_TO_CODE(encode, ss, s);
        if (0 == onig_is_code_in_cc_len(mb_len, code, columns))
          goto fail;
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR:
      MOP_IN(OP_ANYCHAR);
      DATA_ENSURE(1);
      flags = enclen(encode, s);
      DATA_ENSURE(flags);
      if (ONIGENC_IS_MBC_NEWLINE(encode, s, end))
        goto fail;
      s += flags;
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML:
      MOP_IN(OP_ANYCHAR_ML);
      DATA_ENSURE(1);
      flags = enclen(encode, s);
      DATA_ENSURE(flags);
      s += flags;
      MOP_OUT;
      break;
    case OP_ANYCHAR_STAR:
      MOP_IN(OP_ANYCHAR_STAR);
      while (DATA_ENSURE_CHECK1) {
        STACK_PUSH_ALT(p, s, sprev);
        flags = enclen(encode, s);
        DATA_ENSURE(flags);
        if (ONIGENC_IS_MBC_NEWLINE(encode, s, end))
          goto fail;
        sprev = s;
        s += flags;
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML_STAR:
      MOP_IN(OP_ANYCHAR_ML_STAR);
      for (; DATA_ENSURE_CHECK1;) {
        STACK_PUSH_ALT(p, s, sprev);
        flags = enclen(encode, s);
        if (1 < flags) {
          DATA_ENSURE(flags);
          sprev = s;
          s += flags;
        } else {
          sprev = s;
          s++;
        }
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR_STAR_PEEK_NEXT:
      MOP_IN(OP_ANYCHAR_STAR_PEEK_NEXT);
      for (; DATA_ENSURE_CHECK1;) {
        if (*p == *s) {
          STACK_PUSH_ALT(p + 1, s, sprev);
        }
        flags = enclen(encode, s);
        DATA_ENSURE(flags);
        if (ONIGENC_IS_MBC_NEWLINE(encode, s, end))
          goto fail;
        sprev = s;
        s += flags;
      }
      p++;
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML_STAR_PEEK_NEXT:
      MOP_IN(OP_ANYCHAR_ML_STAR_PEEK_NEXT);
      while (DATA_ENSURE_CHECK1) {
        if (*p == *s) {
          STACK_PUSH_ALT(p + 1, s, sprev);
        }
        flags = enclen(encode, s);
        if (flags > 1) {
          DATA_ENSURE(flags);
          sprev = s;
          s += flags;
        } else {
          sprev = s;
          s++;
        }
      }
      p++;
      MOP_OUT;
      break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_ANYCHAR_STAR:
      MOP_IN(OP_STATE_CHECK_ANYCHAR_STAR);
      GET_STATE_CHECK_NUM_INC(start, p);
      for (; DATA_ENSURE_CHECK1;) {
        STATE_CHECK_VAL(scv, start);
        if (scv)
          goto fail;
        STACK_PUSH_ALT_WITH_STATE_CHECK(p, s, sprev, start);
        flags = enclen(encode, s);
        DATA_ENSURE(flags);
        if (ONIGENC_IS_MBC_NEWLINE(encode, s, end))
          goto fail;
        sprev = s;
        s += flags;
      }
      MOP_OUT;
      break;
    case OP_STATE_CHECK_ANYCHAR_ML_STAR:
      MOP_IN(OP_STATE_CHECK_ANYCHAR_ML_STAR);
      GET_STATE_CHECK_NUM_INC(start, p);
      while (DATA_ENSURE_CHECK1) {
        STATE_CHECK_VAL(scv, start);
        if (scv)
          goto fail;
        STACK_PUSH_ALT_WITH_STATE_CHECK(p, s, sprev, start);
        flags = enclen(encode, s);
        if (flags > 1) {
          DATA_ENSURE(flags);
          sprev = s;
          s += flags;
        } else {
          sprev = s;
          s++;
        }
      }
      MOP_OUT;
      break;
#endif case OP_WORD:
      MOP_IN(OP_WORD);
      DATA_ENSURE(1);
      if (!ONIGENC_IS_MBC_WORD(encode, s, end))
        goto fail;
      s += enclen(encode, s);
      MOP_OUT;
      break;
    case OP_NOT_WORD:
      MOP_IN(OP_NOT_WORD);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_WORD(encode, s, end))
        goto fail;
      s += enclen(encode, s);
      MOP_OUT;
      break;
    case OP_WORD_BOUND:
      MOP_IN(OP_WORD_BOUND);
      if (ON_STR_BEGIN(s)) {
        DATA_ENSURE(1);
        if (!ONIGENC_IS_MBC_WORD(encode, s, end))
          goto fail;
      } else if (ON_STR_END(s)) {
        if (!ONIGENC_IS_MBC_WORD(encode, sprev, end))
          goto fail;
      } else {
        if (ONIGENC_IS_MBC_WORD(encode, s, end) ==
            ONIGENC_IS_MBC_WORD(encode, sprev, end))
          goto fail;
      }
      MOP_OUT;
      continue;
      break;
    case OP_NOT_WORD_BOUND:
      MOP_IN(OP_NOT_WORD_BOUND);
      if (ON_STR_BEGIN(s)) {
        if (DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD(encode, s, end))
          goto fail;
      } else if (ON_STR_END(s)) {
        if (ONIGENC_IS_MBC_WORD(encode, sprev, end))
          goto fail;
      } else {
        if (ONIGENC_IS_MBC_WORD(encode, s, end) !=
            ONIGENC_IS_MBC_WORD(encode, sprev, end))
          goto fail;
      }
      MOP_OUT;
      continue;
      break;
#ifdef USE_WORD_BEGIN_END case OP_WORD_BEGIN:
      MOP_IN(OP_WORD_BEGIN);
      if (DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD(encode, s, end)) {
        if (ON_STR_BEGIN(s) || !ONIGENC_IS_MBC_WORD(encode, sprev, end)) {
          MOP_OUT;
          continue;
        }
      }
      goto fail;
      break;
    case OP_WORD_END:
      MOP_IN(OP_WORD_END);
      if (!ON_STR_BEGIN(s) && ONIGENC_IS_MBC_WORD(encode, sprev, end)) {
        if (ON_STR_END(s) || !ONIGENC_IS_MBC_WORD(encode, s, end)) {
          MOP_OUT;
          continue;
        }
      }
      goto fail;
      break;
#endif case OP_BEGIN_BUF:
      MOP_IN(OP_BEGIN_BUF);
      if (!ON_STR_BEGIN(s)) goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_END_BUF:
      MOP_IN(OP_END_BUF);
      if (!ON_STR_END(s))
        goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_BEGIN_LINE:
      MOP_IN(OP_BEGIN_LINE);
      if (ON_STR_BEGIN(s)) {
        if (IS_NOTBOL(pat->options))
          goto fail;
        MOP_OUT;
        continue;
      } else if (ONIGENC_IS_MBC_NEWLINE(encode, sprev, end) && !ON_STR_END(s)) {
        MOP_OUT;
        continue;
      }
      goto fail;
      break;
    case OP_END_LINE:
      MOP_IN(OP_END_LINE);
      if (ON_STR_END(s)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
            IS_EMPTY_STR || !ONIGENC_IS_MBC_NEWLINE(encode, sprev, end)) {
#endif if (IS_NOTEOL(msa->options)) goto fail;
          MOP_OUT;
          continue;
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
        }
#endif
      } else if (ONIGENC_IS_MBC_NEWLINE(encode, s, end)) {
        MOP_OUT;
        continue;
      }
#ifdef USE_CRNL_AS_LINE_TERMINATOR else if (ONIGENC_IS_MBC_CRNL(encode, s,
                                                                      end)) {
        MOP_OUT;
        continue;
      }
#endif goto fail;
      break;
    case OP_SEMI_END_BUF:
      MOP_IN(OP_SEMI_END_BUF);
      if (ON_STR_END(s)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
            IS_EMPTY_STR || !ONIGENC_IS_MBC_NEWLINE(encode, sprev, end)) {
#endif if (IS_NOTEOL(msa->options)) goto fail;
          MOP_OUT;
          continue;
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
        }
#endif
      } else if (ONIGENC_IS_MBC_NEWLINE(encode, s, end) &&
                 ON_STR_END(s + enclen(encode, s))) {
        MOP_OUT;
        continue;
      }
#ifdef USE_CRNL_AS_LINE_TERMINATOR else if (ONIGENC_IS_MBC_CRNL(encode, s,
                                                                      end)) {
        UChar *ss = s + enclen(encode, s);
        ss += enclen(encode, ss);
        if (ON_STR_END(ss)) {
          MOP_OUT;
          continue;
        }
      }
#endif goto fail;
      break;
    case OP_BEGIN_POSITION:
      MOP_IN(OP_BEGIN_POSITION);
      if (s != pat->start)
        goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_START_PUSH:
      MOP_IN(OP_MEMORY_START_PUSH);
      GET_MEMNUM_INC(start, p);
      STACK_PUSH_MEM_START(start, s);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_START:
      MOP_IN(OP_MEMORY_START);
      GET_MEMNUM_INC(start, p);
      mem_start_stk[start] = (OnigStackIndex)((void *)s);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END_PUSH:
      MOP_IN(OP_MEMORY_END_PUSH);
      GET_MEMNUM_INC(start, p);
      STACK_PUSH_MEM_END(start, s);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END:
      MOP_IN(OP_MEMORY_END);
      GET_MEMNUM_INC(start, p);
      mem_end_stk[start] = (OnigStackIndex)((void *)s);
      MOP_OUT;
      continue;
      break;
#ifdef USE_SUBEXP_CALL case OP_MEMORY_END_PUSH_REC:
      MOP_IN(OP_MEMORY_END_PUSH_REC);
      GET_MEMNUM_INC(start, p);
      STACK_GET_MEM_START(start, chunk);
      STACK_PUSH_MEM_END(start, s);
      mem_start_stk[start] = GET_STACK_INDEX(chunk);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END_REC:
      MOP_IN(OP_MEMORY_END_REC);
      GET_MEMNUM_INC(start, p);
      mem_end_stk[start] = (OnigStackIndex)((void *)s);
      STACK_GET_MEM_START(start, chunk);
      if (BIT_STATUS_AT(reg->bt_mem_start, start))
        mem_start_stk[start] = GET_STACK_INDEX(chunk);
      else
        mem_start_stk[start] = (OnigStackIndex)((void *)chunk->u.start.pstr);
      STACK_PUSH_MEM_END_MARK(start);
      MOP_OUT;
      continue;
      break;
#endif case OP_BACKREF1:
      MOP_IN(OP_BACKREF1);
      start = 1;
      goto backref;
      break;
    case OP_BACKREF2:
      MOP_IN(OP_BACKREF2);
      start = 2;
      goto backref;
      break;
    case OP_BACKREFN:
      MOP_IN(OP_BACKREFN);
      GET_MEMNUM_INC(start, p);
    backref: {
      int len;
      UChar *pstart, *in;
      if (start > num_mem)
        goto fail;
      if (mem_end_stk[start] == INVALID_STACK_INDEX)
        goto fail;
      if (mem_start_stk[start] == INVALID_STACK_INDEX)
        goto fail;
      if (BIT_STATUS_AT(reg->bt_mem_start, start))
        pstart = STACK_AT(mem_start_stk[start])->u.start.pstr;
      else
        pstart = (UChar *)((void *)mem_start_stk[start]);
      in = (BIT_STATUS_AT(reg->bt_mem_end, start)
                ? STACK_AT(mem_end_stk[start])->u.start.pstr
                : (UChar *)((void *)mem_end_stk[start]));
      flags = in - pstart;
      DATA_ENSURE(flags);
      sprev = s;
      STRING_CMP(pstart, s, flags);
      for (; sprev + (len = enclen(encode, sprev)) < s;) {
        sprev += len;
      }
      MOP_OUT;
      continue;
    } break;
    case OP_BACKREFN_IC:
      MOP_IN(OP_BACKREFN_IC);
      GET_MEMNUM_INC(start, p);
      {
        int len;
        UChar *pstart, *in;
        if (start > num_mem)
          goto fail;
        if (mem_end_stk[start] == INVALID_STACK_INDEX)
          goto fail;
        if (mem_start_stk[start] == INVALID_STACK_INDEX)
          goto fail;
        if (BIT_STATUS_AT(reg->bt_mem_start, start))
          pstart = STACK_AT(mem_start_stk[start])->u.start.pstr;
        else
          pstart = (UChar *)((void *)mem_start_stk[start]);
        in = (BIT_STATUS_AT(reg->bt_mem_end, start)
                  ? STACK_AT(mem_end_stk[start])->u.start.pstr
                  : (UChar *)((void *)mem_end_stk[start]));
        flags = in - pstart;
        DATA_ENSURE(flags);
        sprev = s;
        STRING_CMP_IC(duration, pstart, &s, flags);
        while (sprev + (len = enclen(encode, sprev)) < s)
          sprev += len;
        MOP_OUT;
        continue;
      }
      break;
    case OP_BACKREF_MULTI:
      MOP_IN(OP_BACKREF_MULTI);
      {
        int len, l_tcp;
        UChar *pstart, *in, *infile;
        GET_LENGTH_INC(tlen, p);
        for (size_offset = 0; size_offset < tlen; size_offset++) {
          GET_MEMNUM_INC(start, p);
          if (mem_end_stk[start] == INVALID_STACK_INDEX)
            continue;
          if (mem_start_stk[start] == INVALID_STACK_INDEX)
            continue;
          if (BIT_STATUS_AT(reg->bt_mem_start, start))
            pstart = STACK_AT(mem_start_stk[start])->u.start.pstr;
          else
            pstart = (UChar *)((void *)mem_start_stk[start]);
          in = (BIT_STATUS_AT(reg->bt_mem_end, start)
                    ? STACK_AT(mem_end_stk[start])->u.start.pstr
                    : (UChar *)((void *)mem_end_stk[start]));
          flags = in - pstart;
          DATA_ENSURE(flags);
          sprev = s;
          infile = s;
          STRING_CMP_VALUE(pstart, infile, flags, l_tcp);
          if (l_tcp)
            continue;
          s = infile;
          for (; sprev + (len = enclen(encode, sprev)) < s;) {
            sprev += len;
          }
          p += (SIZE_MEMNUM * (tlen - size_offset - 1));
          break;
        }
        if (size_offset == tlen)
          goto fail;
        MOP_OUT;
        continue;
      }
      break;
    case OP_BACKREF_MULTI_IC:
      MOP_IN(OP_BACKREF_MULTI_IC);
      {
        int len, l_tcp;
        UChar *pstart, *in, *infile;
        GET_LENGTH_INC(tlen, p);
        for (size_offset = 0; size_offset < tlen; size_offset++) {
          GET_MEMNUM_INC(start, p);
          if (mem_end_stk[start] == INVALID_STACK_INDEX)
            continue;
          if (mem_start_stk[start] == INVALID_STACK_INDEX)
            continue;
          if (BIT_STATUS_AT(reg->bt_mem_start, start))
            pstart = STACK_AT(mem_start_stk[start])->u.start.pstr;
          else
            pstart = (UChar *)((void *)mem_start_stk[start]);
          in = (BIT_STATUS_AT(reg->bt_mem_end, start)
                    ? STACK_AT(mem_end_stk[start])->u.start.pstr
                    : (UChar *)((void *)mem_end_stk[start]));
          flags = in - pstart;
          DATA_ENSURE(flags);
          sprev = s;
          infile = s;
          STRING_CMP_VALUE_IC(duration, pstart, &infile, flags, l_tcp);
          if (l_tcp)
            continue;
          s = infile;
          for (; sprev + (len = enclen(encode, sprev)) < s;) {
            sprev += len;
          }
          p += (SIZE_MEMNUM * (tlen - size_offset - 1));
          break;
        }
        if (size_offset == tlen)
          goto fail;
        MOP_OUT;
        continue;
      }
      break;
#ifdef USE_BACKREF_WITH_LEVEL case OP_BACKREF_WITH_LEVEL: {
      int len;
      OnigOptionType ic;
      LengthType level;
      GET_OPTION_INC(ic, p);
      GET_LENGTH_INC(level, p);
      GET_LENGTH_INC(tlen, p);
      sprev = s;
      if (backref_match_at_nested_level(reg, bin, user, ic, duration,
                                        (int)level, (int)tlen, p, &s, end)) {
        while (sprev + (len = enclen(encode, sprev)) < s)
          sprev += len;
        p += (SIZE_MEMNUM * tlen);
      } else
        goto fail;
      MOP_OUT;
      continue;
    } break;
#endif #if 0 case OP_SET_OPTION_PUSH:
      MOP_IN(OP_SET_OPTION_PUSH);
      GET_OPTION_INC(pdev, p);
      STACK_PUSH_ALT(p, s, sprev);
      p += SIZE_OP_SET_OPTION + SIZE_OP_FAIL;
      MOP_OUT;
      continue;
      break;
    case OP_SET_OPTION:
      MOP_IN(OP_SET_OPTION);
      GET_OPTION_INC(pdev, p);
      MOP_OUT;
      continue;
      break;
#endif case OP_NULL_CHECK_START:
      MOP_IN(OP_NULL_CHECK_START);
      GET_MEMNUM_INC(start, p);
      STACK_PUSH_NULL_CHECK_START(start, s);
      MOP_OUT;
      continue;
      break;
    case OP_NULL_CHECK_END:
      MOP_IN(OP_NULL_CHECK_END);
      {
        int isnull;
        GET_MEMNUM_INC(start, p);
        STACK_NULL_CHECK(isnull, start, s);
        if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(stderr,
                                          "NULL_CHECK_END: skip  id:%d, s:%d\n",
                                          (int)start, (int)s);
#endif null_check_found : switch (*p++) {
          case OP_JUMP:
          case OP_PUSH:
            p += SIZE_RELADDR;
            break;
          case OP_REPEAT_INC:
          case OP_REPEAT_INC_NG:
          case OP_REPEAT_INC_SG:
          case OP_REPEAT_INC_NG_SG:
            p += SIZE_MEMNUM;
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
        GET_MEMNUM_INC(start, p);
        STACK_NULL_CHECK_MEMST(isnull, start, s, reg);
        if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END_MEMST: skip  id:%d, s:%d\n", (int)start,
              (int)s);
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
        GET_MEMNUM_INC(start, p);
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT
            STACK_NULL_CHECK_MEMST_REC(isnull, start, s, reg);
#else STACK_NULL_CHECK_REC(isnull, start, s);
#endif if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END_MEMST_PUSH: skip  id:%d, s:%d\n",
              (int)start, (int)s);
#endif if (isnull == -1) goto fail;
          goto null_check_found;
        }
        else {
          STACK_PUSH_NULL_CHECK_END(start);
        }
      }
      MOP_OUT;
      continue;
      break;
#endif case OP_JUMP:
      MOP_IN(OP_JUMP);
      GET_RELADDR_INC(addr, p);
      p += addr;
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_PUSH:
      MOP_IN(OP_PUSH);
      GET_RELADDR_INC(addr, p);
      STACK_PUSH_ALT(p + addr, s, sprev);
      MOP_OUT;
      continue;
      break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_PUSH:
      MOP_IN(OP_STATE_CHECK_PUSH);
      GET_STATE_CHECK_NUM_INC(start, p);
      STATE_CHECK_VAL(scv, start);
      if (scv)
        goto fail;
      GET_RELADDR_INC(addr, p);
      STACK_PUSH_ALT_WITH_STATE_CHECK(p + addr, s, sprev, start);
      MOP_OUT;
      continue;
      break;
    case OP_STATE_CHECK_PUSH_OR_JUMP:
      MOP_IN(OP_STATE_CHECK_PUSH_OR_JUMP);
      GET_STATE_CHECK_NUM_INC(start, p);
      GET_RELADDR_INC(addr, p);
      STATE_CHECK_VAL(scv, start);
      if (scv) {
        p += addr;
      } else {
        STACK_PUSH_ALT_WITH_STATE_CHECK(p + addr, s, sprev, start);
      }
      MOP_OUT;
      continue;
      break;
    case OP_STATE_CHECK:
      MOP_IN(OP_STATE_CHECK);
      GET_STATE_CHECK_NUM_INC(start, p);
      STATE_CHECK_VAL(scv, start);
      if (scv)
        goto fail;
      STACK_PUSH_STATE_CHECK(s, start);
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
      GET_RELADDR_INC(addr, p);
      if (*p == *s && DATA_ENSURE_CHECK1) {
        p++;
        STACK_PUSH_ALT(p + addr, s, sprev);
        MOP_OUT;
        continue;
      }
      p += (addr + 1);
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_IF_PEEK_NEXT:
      MOP_IN(OP_PUSH_IF_PEEK_NEXT);
      GET_RELADDR_INC(addr, p);
      if (*p == *s) {
        p++;
        STACK_PUSH_ALT(p + addr, s, sprev);
        MOP_OUT;
        continue;
      }
      p++;
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT:
      MOP_IN(OP_REPEAT);
      {
        GET_MEMNUM_INC(start, p);
        GET_RELADDR_INC(addr, p);
        STACK_ENSURE(1);
        total_len[start] = GET_STACK_INDEX(bin);
        STACK_PUSH_REPEAT(start, p);
        if (reg->repeat_range[start].lower == 0) {
          STACK_PUSH_ALT(p + addr, s, sprev);
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT_NG:
      MOP_IN(OP_REPEAT_NG);
      {
        GET_MEMNUM_INC(start, p);
        GET_RELADDR_INC(addr, p);
        STACK_ENSURE(1);
        total_len[start] = GET_STACK_INDEX(bin);
        STACK_PUSH_REPEAT(start, p);
        if (reg->repeat_range[start].lower == 0) {
          STACK_PUSH_ALT(p, s, sprev);
          p += addr;
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT_INC:
      MOP_IN(OP_REPEAT_INC);
      GET_MEMNUM_INC(start, p);
      bit = total_len[start];
      chunk = STACK_AT(bit);
    repeat_inc:
      chunk->u.parent.range++;
      if (chunk->u.parent.range >= reg->repeat_range[start].fs) {
      } else if (chunk->u.parent.range >= reg->repeat_range[start].lower) {
        STACK_PUSH_ALT(p, s, sprev);
        p = STACK_AT(bit)->u.parent.pcode;
      } else {
        p = chunk->u.parent.pcode;
      }
      STACK_PUSH_REPEAT_INC(bit);
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_REPEAT_INC_SG:
      MOP_IN(OP_REPEAT_INC_SG);
      GET_MEMNUM_INC(start, p);
      STACK_GET_REPEAT(start, chunk);
      bit = GET_STACK_INDEX(chunk);
      goto repeat_inc;
      break;
    case OP_REPEAT_INC_NG:
      MOP_IN(OP_REPEAT_INC_NG);
      GET_MEMNUM_INC(start, p);
      bit = total_len[start];
      chunk = STACK_AT(bit);
    repeat_inc_ng:
      chunk->u.parent.range++;
      if (chunk->u.parent.range < reg->repeat_range[start].fs) {
        if (chunk->u.parent.range >= reg->repeat_range[start].lower) {
          UChar *pcode = chunk->u.parent.pcode;
          STACK_PUSH_REPEAT_INC(bit);
          STACK_PUSH_ALT(pcode, s, sprev);
        } else {
          p = chunk->u.parent.pcode;
          STACK_PUSH_REPEAT_INC(bit);
        }
      } else if (chunk->u.parent.range == reg->repeat_range[start].fs) {
        STACK_PUSH_REPEAT_INC(bit);
      }
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_REPEAT_INC_NG_SG:
      MOP_IN(OP_REPEAT_INC_NG_SG);
      GET_MEMNUM_INC(start, p);
      STACK_GET_REPEAT(start, chunk);
      bit = GET_STACK_INDEX(chunk);
      goto repeat_inc_ng;
      break;
    case OP_PUSH_POS:
      MOP_IN(OP_PUSH_POS);
      STACK_PUSH_POS(s, sprev);
      MOP_OUT;
      continue;
      break;
    case OP_POP_POS:
      MOP_IN(OP_POP_POS);
      {
        STACK_POS_END(chunk);
        s = chunk->u.ses.pstr;
        sprev = chunk->u.ses.threshold_image;
      }
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_POS_NOT:
      MOP_IN(OP_PUSH_POS_NOT);
      GET_RELADDR_INC(addr, p);
      STACK_PUSH_POS_NOT(p + addr, s, sprev);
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
      GET_LENGTH_INC(tlen, p);
      s = (UChar *)ONIGENC_STEP_BACK(encode, green, s, (int)tlen);
      if (IS_NULL(s))
        goto fail;
      sprev = (UChar *)onigenc_get_prev_char_head(encode, green, s);
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_LOOK_BEHIND_NOT:
      MOP_IN(OP_PUSH_LOOK_BEHIND_NOT);
      GET_RELADDR_INC(addr, p);
      GET_LENGTH_INC(tlen, p);
      q = (UChar *)ONIGENC_STEP_BACK(encode, green, s, (int)tlen);
      if (IS_NULL(q)) {
        p += addr;
      } else {
        STACK_PUSH_LOOK_BEHIND_NOT(p + addr, s, sprev);
        s = q;
        sprev = (UChar *)onigenc_get_prev_char_head(encode, green, s);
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
      GET_ABSADDR_INC(addr, p);
      STACK_PUSH_CALL_FRAME(p);
      p = reg->p + addr;
      MOP_OUT;
      continue;
      break;
    case OP_RETURN:
      MOP_IN(OP_RETURN);
      STACK_RETURN(p);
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
      p = bin->u.ses.pcode;
      s = bin->u.ses.pstr;
      sprev = bin->u.ses.threshold_image;
#ifdef USE_COMBINATION_EXPLOSION_CHECK if (bin->u.ses.off != 0) {
        bin->type = STK_STATE_CHECK_MARK;
        bin++;
      }
#endif MOP_OUT;
      continue;
      break;
    default:
      goto bytecode_error;
    }
    sprev = avpkt;
  }
finish:
  STACK_SAVE;
  return to;
#ifdef ONIG_DEBUG stack_error : STACK_SAVE;
  return ONIGERR_STACK_BUG;
#endif bytecode_error : STACK_SAVE;
  return ONIGERR_UNDEFINED_BYTECODE;
unexpected_bytecode_error:
  STACK_SAVE;
  return ONIGERR_UNEXPECTED_BYTECODE;
}