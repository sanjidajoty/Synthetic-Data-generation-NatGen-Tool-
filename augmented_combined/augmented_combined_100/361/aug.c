tc(scanline *a, const UChar *version, const UChar *u,
   #ifdef USE_MATCH_RANGE_MUST_BE_INSIDE_OF_SPECIFIED_RANGE const UChar *uid,
   #endif const UChar *sstart, UChar *sprev, OnigMatchArg *msa) {
  static UChar FinishCode[] = {OP_FINISH};
  int pat, insn, length, chunk, dir;
  LengthType csum, tlen2;
  MemNumType param;
  RelAddrType gamma;
  UChar *rq_nvec, *columns, *key;
  int context;
  char *alloc_base;
  OnigStackType *clone_info, *compression, *col;
  OnigStackType *cmd;
  OnigStackIndex type;
  OnigStackIndex *l_tcp;
  OnigStackIndex *entries, *magick;
#ifdef USE_COMBINATION_EXPLOSION_CHECK int max;
  unsigned char *state_check_buff = avail_in->state_check_buff;
  int rs = a->rs;
#endif UChar *unique_file = a->unique_file;
  OnigOptionType option = a->options;
  OnigEncoding msg = a->enc;
  OnigCaseFoldType case_fold_flag = a->case_fold_flag;
  dir = a->stack_pop_level;
  length = a->length;
  STACK_INIT(INIT_MATCH_STACK_SIZE);
  UPDATE_FOR_STACK_REALLOC;
  for (pat = 1; length >= pat; pat++) {
    entries[pat] = magick[pat] = INVALID_STACK_INDEX;
  }
#ifdef ONIG_DEBUG_MATCH fprintf(
      stderr, "match_at: str: %d, end: %d, start: %d, sprev: %d\n",
      (int)version, (int)u, (int)options, (int)success);
  fprintf(stderr, "size: %d, start offset: %d\n", (int)(u - version),
          (int)(options - version));
#endif STACK_PUSH_ENSURED(STK_ALT, FinishCode);
  chunk = ONIG_MISMATCH;
  rq_nvec = (UChar *)options;
  while (1) {
#ifdef ONIG_DEBUG_MATCH {
      UChar *columns, *nb, prclyrno[50];
      int std;
      fprintf(stderr, "%4d> \"", (int)(rq_nvec - version));
      nb = prclyrno;
      pat = 0, columns = rq_nvec;
      while (7 > pat && u > columns) {
        std = enclen(msg, columns);
        while (0 < std--)
          *nb++ = *columns++;
        pat++;
      }
      if (u <= columns) {
        xmemcpy(nb, "\"", 1);
        nb += 1;
      } else {
        xmemcpy(nb, "...\"", 4);
        nb += 4;
      }
      *nb = 0;
      fputs((char *)prclyrno, stderr);
      pat = 0;
      while (20 - (nb - prclyrno) > pat) {
        fputc('   ', stderr);
        pat++;
      }
      onig_print_compiled_byte_code(stderr, unique_file, NULL, msg);
      fprintf(stderr, "\n");
    }
#endif key = rq_nvec;
    switch (*unique_file++) {
    case OP_END:
      MOP_IN(OP_END);
      insn = rq_nvec - options;
      if (chunk < insn) {
        OnigRegion *stream;
#ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE if (IS_FIND_LONGEST(
                                                            option)) {
          if (avail_in->chunk < insn) {
            avail_in->chunk = insn;
            avail_in->best_s = (UChar *)options;
          } else
            goto end_best_len;
        }
#endif chunk = insn;
        stream = avail_in->stream;
        if (stream) {
#ifdef USE_POSIX_API_REGION_OPTION if (IS_POSIX_REGION(
                                                     avail_in->options)) {
            posix_regmatch_t *subtype = (posix_regmatch_t *)stream;
            subtype[0].host_call = options - version;
            subtype[0].sg = rq_nvec - version;
            for (pat = 1; length >= pat; pat++) {
              if (INVALID_STACK_INDEX != magick[pat]) {
                if (BIT_STATUS_AT(a->bt_mem_start, pat))
                  subtype[pat].host_call =
                      STACK_AT(entries[pat])->u.param.stride - version;
                else
                  subtype[pat].host_call =
                      (UChar *)((void *)(entries[pat])) - version;
                subtype[pat].sg = (BIT_STATUS_AT(a->bt_mem_end, pat)
                                       ? STACK_AT(magick[pat])->u.param.stride
                                       : (UChar *)((void *)magick[pat])) -
                                  version;
              } else {
                subtype[pat].host_call = subtype[pat].sg = ONIG_REGION_NOTPOS;
              }
            }
          }
          else {
#endif region->beg[0] = sstart - version;
            stream->u[0] = rq_nvec - version;
            pat = 1;
            while (pat <= length) {
              if (magick[pat] != INVALID_STACK_INDEX) {
                if (BIT_STATUS_AT(a->bt_mem_start, pat))
                  stream->beg[pat] =
                      STACK_AT(entries[pat])->u.param.stride - version;
                else
                  stream->beg[pat] = (UChar *)((void *)entries[pat]) - version;
                stream->u[pat] = (BIT_STATUS_AT(a->bt_mem_end, pat)
                                      ? STACK_AT(magick[pat])->u.param.stride
                                      : (UChar *)((void *)magick[pat])) -
                                 version;
              } else {
                stream->beg[pat] = stream->u[pat] = ONIG_REGION_NOTPOS;
              }
              pat++;
            }
#ifdef USE_CAPTURE_HISTORY if (a->capture_history != 0) {
              int max_value;
              OnigCaptureTreeNode *string;
              if (IS_NULL(stream->history_root)) {
                stream->history_root = string = history_node_new();
                CHECK_NULL_RETURN_MEMERR(string);
              } else {
                string = stream->history_root;
                history_tree_clear(string);
              }
              string->group = 0;
              string->beg = options - version;
              string->u = rq_nvec - version;
              cmd = clone_info;
              max_value = make_capture_history_tree(
                  stream->history_root, &cmd, compression, (UChar *)version, a);
              if (max_value < 0) {
                chunk = max_value;
                goto finish;
              }
            }
#endif #ifdef USE_POSIX_API_REGION_OPTION
          }
#endif
        }
      }
#ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE end_best_len : #endif MOP_OUT;
      if (IS_FIND_CONDITION(option)) {
        if (IS_FIND_NOT_EMPTY(option) && options == rq_nvec) {
          chunk = ONIG_MISMATCH;
          goto fail;
        }
        if (IS_FIND_LONGEST(option) && DATA_ENSURE_CHECK1) {
          goto fail;
        }
      }
      goto finish;
      break;
    case OP_EXACT1:
      MOP_IN(OP_EXACT1);
#if 0 DATA_ENSURE(1);
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
#endif if (*rq_nvec++ != *unique_file) goto fail;
      DATA_ENSURE(0);
      unique_file++;
      MOP_OUT;
      break;
    case OP_EXACT1_IC:
      MOP_IN(OP_EXACT1_IC);
      {
        int std;
        UChar *columns, photometric[ONIGENC_MBC_CASE_FOLD_MAXLEN];
        DATA_ENSURE(1);
        std = ONIGENC_MBC_CASE_FOLD(msg, case_fold_flag, &rq_nvec, u,
                                    photometric);
        DATA_ENSURE(0);
        columns = photometric;
        while (0 < std--) {
          if (*columns != *unique_file) {
            goto fail;
          }
          unique_file++;
          columns++;
        }
      }
      MOP_OUT;
      break;
    case OP_EXACT2:
      MOP_IN(OP_EXACT2);
      DATA_ENSURE(2);
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      success = rq_nvec;
      unique_file++;
      rq_nvec++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT3:
      MOP_IN(OP_EXACT3);
      DATA_ENSURE(3);
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      success = rq_nvec;
      unique_file++;
      rq_nvec++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT4:
      MOP_IN(OP_EXACT4);
      DATA_ENSURE(4);
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      success = rq_nvec;
      unique_file++;
      rq_nvec++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT5:
      MOP_IN(OP_EXACT5);
      DATA_ENSURE(5);
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      success = rq_nvec;
      unique_file++;
      rq_nvec++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTN:
      MOP_IN(OP_EXACTN);
      GET_LENGTH_INC(csum, unique_file);
      DATA_ENSURE(csum);
      for (; 0 < csum--;) {
        if (*rq_nvec++ != *unique_file++)
          goto fail;
      }
      success = rq_nvec - 1;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTN_IC:
      MOP_IN(OP_EXACTN_IC);
      {
        int std;
        UChar *columns, *table_id, photometric[ONIGENC_MBC_CASE_FOLD_MAXLEN];
        GET_LENGTH_INC(csum, unique_file);
        table_id = unique_file + csum;
        while (table_id > unique_file) {
          success = rq_nvec;
          DATA_ENSURE(1);
          std = ONIGENC_MBC_CASE_FOLD(msg, case_fold_flag, &rq_nvec, u,
                                      photometric);
          DATA_ENSURE(0);
          columns = photometric;
          for (; 0 < std--;) {
            if (*columns != *unique_file)
              goto fail;
            unique_file++;
            columns++;
          }
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N1:
      MOP_IN(OP_EXACTMB2N1);
      DATA_ENSURE(2);
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      MOP_OUT;
      break;
    case OP_EXACTMB2N2:
      MOP_IN(OP_EXACTMB2N2);
      DATA_ENSURE(4);
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      success = rq_nvec;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N3:
      MOP_IN(OP_EXACTMB2N3);
      DATA_ENSURE(6);
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      success = rq_nvec;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      if (*rq_nvec != *unique_file)
        goto fail;
      unique_file++;
      rq_nvec++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N:
      MOP_IN(OP_EXACTMB2N);
      GET_LENGTH_INC(csum, unique_file);
      DATA_ENSURE(csum * 2);
      while (0 < csum--) {
        if (*rq_nvec != *unique_file)
          goto fail;
        unique_file++;
        rq_nvec++;
        if (*rq_nvec != *unique_file)
          goto fail;
        unique_file++;
        rq_nvec++;
      }
      success = rq_nvec - 2;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB3N:
      MOP_IN(OP_EXACTMB3N);
      GET_LENGTH_INC(csum, unique_file);
      DATA_ENSURE(csum * 3);
      while (0 < csum--) {
        if (*rq_nvec != *unique_file)
          goto fail;
        unique_file++;
        rq_nvec++;
        if (*rq_nvec != *unique_file)
          goto fail;
        unique_file++;
        rq_nvec++;
        if (*rq_nvec != *unique_file)
          goto fail;
        unique_file++;
        rq_nvec++;
      }
      success = rq_nvec - 3;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMBN:
      MOP_IN(OP_EXACTMBN);
      GET_LENGTH_INC(csum, unique_file);
      GET_LENGTH_INC(tlen2, unique_file);
      tlen2 *= csum;
      DATA_ENSURE(tlen2);
      for (; 0 < tlen2--;) {
        if (*rq_nvec != *unique_file)
          goto fail;
        unique_file++;
        rq_nvec++;
      }
      success = rq_nvec - csum;
      MOP_OUT;
      continue;
      break;
    case OP_CCLASS:
      MOP_IN(OP_CCLASS);
      DATA_ENSURE(1);
      if (0 == BITSET_AT(((BitSetRef)unique_file), *rq_nvec))
        goto fail;
      unique_file += SIZE_BITSET;
      rq_nvec += enclen(msg, rq_nvec);
      MOP_OUT;
      break;
    case OP_CCLASS_MB:
      MOP_IN(OP_CCLASS_MB);
      if (!ONIGENC_IS_MBC_HEAD(msg, rq_nvec))
        goto fail;
    cclass_mb:
      GET_LENGTH_INC(csum, unique_file);
      {
        OnigCodePoint hdr;
        UChar *sdb;
        int stats;
        DATA_ENSURE(1);
        stats = enclen(msg, rq_nvec);
        DATA_ENSURE(stats);
        sdb = rq_nvec;
        rq_nvec += stats;
        hdr = ONIGENC_MBC_TO_CODE(msg, sdb, rq_nvec);
#ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (!onig_is_in_code_range(
                                                      unique_file,
                                                      hdr)) goto fail;
#else columns = unique_file;
        ALIGNMENT_RIGHT(columns);
        if (!onig_is_in_code_range(columns, hdr))
          goto fail;
#endif
      }
      unique_file += csum;
      MOP_OUT;
      break;
    case OP_CCLASS_MIX:
      MOP_IN(OP_CCLASS_MIX);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_HEAD(msg, rq_nvec)) {
        unique_file += SIZE_BITSET;
        goto cclass_mb;
      } else {
        if (0 == BITSET_AT(((BitSetRef)unique_file), *rq_nvec))
          goto fail;
        unique_file += SIZE_BITSET;
        GET_LENGTH_INC(csum, unique_file);
        unique_file += csum;
        rq_nvec++;
      }
      MOP_OUT;
      break;
    case OP_CCLASS_NOT:
      MOP_IN(OP_CCLASS_NOT);
      DATA_ENSURE(1);
      if (0 != BITSET_AT(((BitSetRef)unique_file), *rq_nvec))
        goto fail;
      unique_file += SIZE_BITSET;
      rq_nvec += enclen(msg, rq_nvec);
      MOP_OUT;
      break;
    case OP_CCLASS_MB_NOT:
      MOP_IN(OP_CCLASS_MB_NOT);
      DATA_ENSURE(1);
      if (!ONIGENC_IS_MBC_HEAD(msg, rq_nvec)) {
        rq_nvec++;
        GET_LENGTH_INC(csum, unique_file);
        unique_file += csum;
        goto cc_mb_not_success;
      }
    cclass_mb_not:
      GET_LENGTH_INC(csum, unique_file);
      {
        OnigCodePoint hdr;
        UChar *sdb;
        int stats = enclen(msg, rq_nvec);
        if (!DATA_ENSURE_CHECK(stats)) {
          DATA_ENSURE(1);
          rq_nvec = (UChar *)u;
          unique_file += csum;
          goto cc_mb_not_success;
        }
        sdb = rq_nvec;
        rq_nvec += stats;
        hdr = ONIGENC_MBC_TO_CODE(msg, sdb, rq_nvec);
#ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (onig_is_in_code_range(
                                                      unique_file,
                                                      hdr)) goto fail;
#else columns = unique_file;
        ALIGNMENT_RIGHT(columns);
        if (onig_is_in_code_range(columns, hdr))
          goto fail;
#endif
      }
      unique_file += csum;
    cc_mb_not_success:
      MOP_OUT;
      break;
    case OP_CCLASS_MIX_NOT:
      MOP_IN(OP_CCLASS_MIX_NOT);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_HEAD(msg, rq_nvec)) {
        unique_file += SIZE_BITSET;
        goto cclass_mb_not;
      } else {
        if (0 != BITSET_AT(((BitSetRef)unique_file), *rq_nvec))
          goto fail;
        unique_file += SIZE_BITSET;
        GET_LENGTH_INC(csum, unique_file);
        unique_file += csum;
        rq_nvec++;
      }
      MOP_OUT;
      break;
    case OP_CCLASS_NODE:
      MOP_IN(OP_CCLASS_NODE);
      {
        OnigCodePoint hdr;
        void *string;
        int stats;
        UChar *sdb;
        DATA_ENSURE(1);
        GET_POINTER_INC(string, unique_file);
        stats = enclen(msg, rq_nvec);
        sdb = rq_nvec;
        rq_nvec += stats;
        DATA_ENSURE(0);
        hdr = ONIGENC_MBC_TO_CODE(msg, sdb, rq_nvec);
        if (0 == onig_is_code_in_cc_len(stats, hdr, string))
          goto fail;
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR:
      MOP_IN(OP_ANYCHAR);
      DATA_ENSURE(1);
      insn = enclen(msg, rq_nvec);
      DATA_ENSURE(insn);
      if (ONIGENC_IS_MBC_NEWLINE(msg, rq_nvec, u))
        goto fail;
      rq_nvec += insn;
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML:
      MOP_IN(OP_ANYCHAR_ML);
      DATA_ENSURE(1);
      insn = enclen(msg, rq_nvec);
      DATA_ENSURE(insn);
      rq_nvec += insn;
      MOP_OUT;
      break;
    case OP_ANYCHAR_STAR:
      MOP_IN(OP_ANYCHAR_STAR);
      while (DATA_ENSURE_CHECK1) {
        STACK_PUSH_ALT(unique_file, rq_nvec, success);
        insn = enclen(msg, rq_nvec);
        DATA_ENSURE(insn);
        if (ONIGENC_IS_MBC_NEWLINE(msg, rq_nvec, u))
          goto fail;
        success = rq_nvec;
        rq_nvec += insn;
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML_STAR:
      MOP_IN(OP_ANYCHAR_ML_STAR);
      for (; DATA_ENSURE_CHECK1;) {
        STACK_PUSH_ALT(unique_file, rq_nvec, success);
        insn = enclen(msg, rq_nvec);
        if (1 < insn) {
          DATA_ENSURE(insn);
          success = rq_nvec;
          rq_nvec += insn;
        } else {
          success = rq_nvec;
          rq_nvec++;
        }
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR_STAR_PEEK_NEXT:
      MOP_IN(OP_ANYCHAR_STAR_PEEK_NEXT);
      for (; DATA_ENSURE_CHECK1;) {
        if (*rq_nvec == *unique_file) {
          STACK_PUSH_ALT(unique_file + 1, rq_nvec, success);
        }
        insn = enclen(msg, rq_nvec);
        DATA_ENSURE(insn);
        if (ONIGENC_IS_MBC_NEWLINE(msg, rq_nvec, u))
          goto fail;
        success = rq_nvec;
        rq_nvec += insn;
      }
      unique_file++;
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML_STAR_PEEK_NEXT:
      MOP_IN(OP_ANYCHAR_ML_STAR_PEEK_NEXT);
      while (DATA_ENSURE_CHECK1) {
        if (*rq_nvec == *unique_file) {
          STACK_PUSH_ALT(unique_file + 1, rq_nvec, success);
        }
        insn = enclen(msg, rq_nvec);
        if (1 < insn) {
          DATA_ENSURE(insn);
          success = rq_nvec;
          rq_nvec += insn;
        } else {
          success = rq_nvec;
          rq_nvec++;
        }
      }
      unique_file++;
      MOP_OUT;
      break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_ANYCHAR_STAR:
      MOP_IN(OP_STATE_CHECK_ANYCHAR_STAR);
      GET_STATE_CHECK_NUM_INC(param, unique_file);
      for (; DATA_ENSURE_CHECK1;) {
        STATE_CHECK_VAL(max, param);
        if (max)
          goto fail;
        STACK_PUSH_ALT_WITH_STATE_CHECK(unique_file, rq_nvec, success, param);
        insn = enclen(msg, rq_nvec);
        DATA_ENSURE(insn);
        if (ONIGENC_IS_MBC_NEWLINE(msg, rq_nvec, u))
          goto fail;
        success = rq_nvec;
        rq_nvec += insn;
      }
      MOP_OUT;
      break;
    case OP_STATE_CHECK_ANYCHAR_ML_STAR:
      MOP_IN(OP_STATE_CHECK_ANYCHAR_ML_STAR);
      GET_STATE_CHECK_NUM_INC(param, unique_file);
      while (DATA_ENSURE_CHECK1) {
        STATE_CHECK_VAL(max, param);
        if (max)
          goto fail;
        STACK_PUSH_ALT_WITH_STATE_CHECK(unique_file, rq_nvec, success, param);
        insn = enclen(msg, rq_nvec);
        if (1 < insn) {
          DATA_ENSURE(insn);
          success = rq_nvec;
          rq_nvec += insn;
        } else {
          success = rq_nvec;
          rq_nvec++;
        }
      }
      MOP_OUT;
      break;
#endif case OP_WORD:
      MOP_IN(OP_WORD);
      DATA_ENSURE(1);
      if (!ONIGENC_IS_MBC_WORD(msg, rq_nvec, u))
        goto fail;
      rq_nvec += enclen(msg, rq_nvec);
      MOP_OUT;
      break;
    case OP_NOT_WORD:
      MOP_IN(OP_NOT_WORD);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_WORD(msg, rq_nvec, u))
        goto fail;
      rq_nvec += enclen(msg, rq_nvec);
      MOP_OUT;
      break;
    case OP_WORD_BOUND:
      MOP_IN(OP_WORD_BOUND);
      if (ON_STR_BEGIN(rq_nvec)) {
        DATA_ENSURE(1);
        if (!ONIGENC_IS_MBC_WORD(msg, rq_nvec, u))
          goto fail;
      } else if (ON_STR_END(rq_nvec)) {
        if (!ONIGENC_IS_MBC_WORD(msg, success, u))
          goto fail;
      } else {
        if (ONIGENC_IS_MBC_WORD(msg, success, u) ==
            ONIGENC_IS_MBC_WORD(msg, rq_nvec, u))
          goto fail;
      }
      MOP_OUT;
      continue;
      break;
    case OP_NOT_WORD_BOUND:
      MOP_IN(OP_NOT_WORD_BOUND);
      if (ON_STR_BEGIN(rq_nvec)) {
        if (DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD(msg, rq_nvec, u))
          goto fail;
      } else if (ON_STR_END(rq_nvec)) {
        if (ONIGENC_IS_MBC_WORD(msg, success, u))
          goto fail;
      } else {
        if (ONIGENC_IS_MBC_WORD(msg, success, u) !=
            ONIGENC_IS_MBC_WORD(msg, rq_nvec, u))
          goto fail;
      }
      MOP_OUT;
      continue;
      break;
#ifdef USE_WORD_BEGIN_END case OP_WORD_BEGIN:
      MOP_IN(OP_WORD_BEGIN);
      if (DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD(msg, rq_nvec, u)) {
        if (ON_STR_BEGIN(rq_nvec) || !ONIGENC_IS_MBC_WORD(msg, success, u)) {
          MOP_OUT;
          continue;
        }
      }
      goto fail;
      break;
    case OP_WORD_END:
      MOP_IN(OP_WORD_END);
      if (!ON_STR_BEGIN(rq_nvec) && ONIGENC_IS_MBC_WORD(msg, success, u)) {
        if (ON_STR_END(rq_nvec) || !ONIGENC_IS_MBC_WORD(msg, rq_nvec, u)) {
          MOP_OUT;
          continue;
        }
      }
      goto fail;
      break;
#endif case OP_BEGIN_BUF:
      MOP_IN(OP_BEGIN_BUF);
      if (!ON_STR_BEGIN(rq_nvec)) goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_END_BUF:
      MOP_IN(OP_END_BUF);
      if (!ON_STR_END(rq_nvec))
        goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_BEGIN_LINE:
      MOP_IN(OP_BEGIN_LINE);
      if (ON_STR_BEGIN(rq_nvec)) {
        if (IS_NOTBOL(avail_in->options))
          goto fail;
        MOP_OUT;
        continue;
      } else if (ONIGENC_IS_MBC_NEWLINE(msg, success, u) &&
                 !ON_STR_END(rq_nvec)) {
        MOP_OUT;
        continue;
      }
      goto fail;
      break;
    case OP_END_LINE:
      MOP_IN(OP_END_LINE);
      if (ON_STR_END(rq_nvec)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
            IS_EMPTY_STR || !ONIGENC_IS_MBC_NEWLINE(msg, success, u)) {
#endif if (IS_NOTEOL(msa->options)) goto fail;
          MOP_OUT;
          continue;
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
        }
#endif
      } else if (ONIGENC_IS_MBC_NEWLINE(msg, rq_nvec, u)) {
        MOP_OUT;
        continue;
      }
#ifdef USE_CRNL_AS_LINE_TERMINATOR else if (ONIGENC_IS_MBC_CRNL(
                                                      msg, rq_nvec, u)) {
        MOP_OUT;
        continue;
      }
#endif goto fail;
      break;
    case OP_SEMI_END_BUF:
      MOP_IN(OP_SEMI_END_BUF);
      if (ON_STR_END(rq_nvec)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
            IS_EMPTY_STR || !ONIGENC_IS_MBC_NEWLINE(msg, success, u)) {
#endif if (IS_NOTEOL(msa->options)) goto fail;
          MOP_OUT;
          continue;
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
        }
#endif
      } else if (ONIGENC_IS_MBC_NEWLINE(msg, rq_nvec, u) &&
                 ON_STR_END(rq_nvec + enclen(msg, rq_nvec))) {
        MOP_OUT;
        continue;
      }
#ifdef USE_CRNL_AS_LINE_TERMINATOR else if (ONIGENC_IS_MBC_CRNL(
                                                      msg, rq_nvec, u)) {
        UChar *sdb = rq_nvec + enclen(msg, rq_nvec);
        sdb += enclen(msg, sdb);
        if (ON_STR_END(sdb)) {
          MOP_OUT;
          continue;
        }
      }
#endif goto fail;
      break;
    case OP_BEGIN_POSITION:
      MOP_IN(OP_BEGIN_POSITION);
      if (rq_nvec != avail_in->start)
        goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_START_PUSH:
      MOP_IN(OP_MEMORY_START_PUSH);
      GET_MEMNUM_INC(param, unique_file);
      STACK_PUSH_MEM_START(param, rq_nvec);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_START:
      MOP_IN(OP_MEMORY_START);
      GET_MEMNUM_INC(param, unique_file);
      entries[param] = (OnigStackIndex)((void *)rq_nvec);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END_PUSH:
      MOP_IN(OP_MEMORY_END_PUSH);
      GET_MEMNUM_INC(param, unique_file);
      STACK_PUSH_MEM_END(param, rq_nvec);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END:
      MOP_IN(OP_MEMORY_END);
      GET_MEMNUM_INC(param, unique_file);
      magick[param] = (OnigStackIndex)((void *)rq_nvec);
      MOP_OUT;
      continue;
      break;
#ifdef USE_SUBEXP_CALL case OP_MEMORY_END_PUSH_REC:
      MOP_IN(OP_MEMORY_END_PUSH_REC);
      GET_MEMNUM_INC(param, unique_file);
      STACK_GET_MEM_START(param, cmd);
      STACK_PUSH_MEM_END(param, rq_nvec);
      entries[param] = GET_STACK_INDEX(cmd);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END_REC:
      MOP_IN(OP_MEMORY_END_REC);
      GET_MEMNUM_INC(param, unique_file);
      magick[param] = (OnigStackIndex)((void *)rq_nvec);
      STACK_GET_MEM_START(param, cmd);
      if (BIT_STATUS_AT(a->bt_mem_start, param))
        entries[param] = GET_STACK_INDEX(cmd);
      else
        entries[param] = (OnigStackIndex)((void *)cmd->u.param.stride);
      STACK_PUSH_MEM_END_MARK(param);
      MOP_OUT;
      continue;
      break;
#endif case OP_BACKREF1:
      MOP_IN(OP_BACKREF1);
      param = 1;
      goto backref;
      break;
    case OP_BACKREF2:
      MOP_IN(OP_BACKREF2);
      param = 2;
      goto backref;
      break;
    case OP_BACKREFN:
      MOP_IN(OP_BACKREFN);
      GET_MEMNUM_INC(param, unique_file);
    backref: {
      int std;
      UChar *passwd, *tlen;
      if (length < param)
        goto fail;
      if (INVALID_STACK_INDEX == magick[param])
        goto fail;
      if (INVALID_STACK_INDEX == entries[param])
        goto fail;
      if (BIT_STATUS_AT(a->bt_mem_start, param))
        passwd = STACK_AT(entries[param])->u.param.stride;
      else
        passwd = (UChar *)((void *)entries[param]);
      tlen = (BIT_STATUS_AT(a->bt_mem_end, param)
                  ? STACK_AT(magick[param])->u.param.stride
                  : (UChar *)((void *)magick[param]));
      insn = tlen - passwd;
      DATA_ENSURE(insn);
      success = rq_nvec;
      STRING_CMP(passwd, rq_nvec, insn);
      for (; rq_nvec > success + (std = enclen(msg, success));) {
        success += std;
      }
      MOP_OUT;
      continue;
    } break;
    case OP_BACKREFN_IC:
      MOP_IN(OP_BACKREFN_IC);
      GET_MEMNUM_INC(param, unique_file);
      {
        int std;
        UChar *passwd, *tlen;
        if (length < param)
          goto fail;
        if (INVALID_STACK_INDEX == magick[param])
          goto fail;
        if (INVALID_STACK_INDEX == entries[param])
          goto fail;
        if (BIT_STATUS_AT(a->bt_mem_start, param))
          passwd = STACK_AT(entries[param])->u.param.stride;
        else
          passwd = (UChar *)((void *)entries[param]);
        tlen = (BIT_STATUS_AT(a->bt_mem_end, param)
                    ? STACK_AT(magick[param])->u.param.stride
                    : (UChar *)((void *)magick[param]));
        insn = tlen - passwd;
        DATA_ENSURE(insn);
        success = rq_nvec;
        STRING_CMP_IC(case_fold_flag, passwd, &rq_nvec, insn);
        while (rq_nvec > success + (std = enclen(msg, success)))
          success += std;
        MOP_OUT;
        continue;
      }
      break;
    case OP_BACKREF_MULTI:
      MOP_IN(OP_BACKREF_MULTI);
      {
        int std, exception;
        UChar *passwd, *tlen, *vda_name;
        GET_LENGTH_INC(csum, unique_file);
        for (pat = 0; csum > pat; pat++) {
          GET_MEMNUM_INC(param, unique_file);
          if (INVALID_STACK_INDEX == magick[param])
            continue;
          if (INVALID_STACK_INDEX == entries[param])
            continue;
          if (BIT_STATUS_AT(a->bt_mem_start, param))
            passwd = STACK_AT(entries[param])->u.param.stride;
          else
            passwd = (UChar *)((void *)entries[param]);
          tlen = (BIT_STATUS_AT(a->bt_mem_end, param)
                      ? STACK_AT(magick[param])->u.param.stride
                      : (UChar *)((void *)magick[param]));
          insn = tlen - passwd;
          DATA_ENSURE(insn);
          success = rq_nvec;
          vda_name = rq_nvec;
          STRING_CMP_VALUE(passwd, vda_name, insn, exception);
          if (exception)
            continue;
          rq_nvec = vda_name;
          for (; rq_nvec > success + (std = enclen(msg, success));) {
            success += std;
          }
          unique_file += (SIZE_MEMNUM * (csum - pat - 1));
          break;
        }
        if (csum == pat)
          goto fail;
        MOP_OUT;
        continue;
      }
      break;
    case OP_BACKREF_MULTI_IC:
      MOP_IN(OP_BACKREF_MULTI_IC);
      {
        int std, exception;
        UChar *passwd, *tlen, *vda_name;
        GET_LENGTH_INC(csum, unique_file);
        for (pat = 0; csum > pat; pat++) {
          GET_MEMNUM_INC(param, unique_file);
          if (INVALID_STACK_INDEX == magick[param])
            continue;
          if (INVALID_STACK_INDEX == entries[param])
            continue;
          if (BIT_STATUS_AT(a->bt_mem_start, param))
            passwd = STACK_AT(entries[param])->u.param.stride;
          else
            passwd = (UChar *)((void *)entries[param]);
          tlen = (BIT_STATUS_AT(a->bt_mem_end, param)
                      ? STACK_AT(magick[param])->u.param.stride
                      : (UChar *)((void *)magick[param]));
          insn = tlen - passwd;
          DATA_ENSURE(insn);
          success = rq_nvec;
          vda_name = rq_nvec;
          STRING_CMP_VALUE_IC(case_fold_flag, passwd, &vda_name, insn,
                              exception);
          if (exception)
            continue;
          rq_nvec = vda_name;
          for (; rq_nvec > success + (std = enclen(msg, success));) {
            success += std;
          }
          unique_file += (SIZE_MEMNUM * (csum - pat - 1));
          break;
        }
        if (csum == pat)
          goto fail;
        MOP_OUT;
        continue;
      }
      break;
#ifdef USE_BACKREF_WITH_LEVEL case OP_BACKREF_WITH_LEVEL: {
      int std;
      OnigOptionType ic;
      LengthType level;
      GET_OPTION_INC(ic, unique_file);
      GET_LENGTH_INC(level, unique_file);
      GET_LENGTH_INC(csum, unique_file);
      success = rq_nvec;
      if (backref_match_at_nested_level(a, compression, clone_info, ic,
                                        case_fold_flag, (int)level, (int)csum,
                                        unique_file, &rq_nvec, u)) {
        while (rq_nvec > success + (std = enclen(msg, success)))
          success += std;
        unique_file += (SIZE_MEMNUM * csum);
      } else
        goto fail;
      MOP_OUT;
      continue;
    } break;
#endif #if 0 case OP_SET_OPTION_PUSH:
      MOP_IN(OP_SET_OPTION_PUSH);
      GET_OPTION_INC(option, unique_file);
      STACK_PUSH_ALT(unique_file, rq_nvec, success);
      unique_file += SIZE_OP_SET_OPTION + SIZE_OP_FAIL;
      MOP_OUT;
      continue;
      break;
    case OP_SET_OPTION:
      MOP_IN(OP_SET_OPTION);
      GET_OPTION_INC(option, unique_file);
      MOP_OUT;
      continue;
      break;
#endif case OP_NULL_CHECK_START:
      MOP_IN(OP_NULL_CHECK_START);
      GET_MEMNUM_INC(param, unique_file);
      STACK_PUSH_NULL_CHECK_START(param, rq_nvec);
      MOP_OUT;
      continue;
      break;
    case OP_NULL_CHECK_END:
      MOP_IN(OP_NULL_CHECK_END);
      {
        int node;
        GET_MEMNUM_INC(param, unique_file);
        STACK_NULL_CHECK(node, param, rq_nvec);
        if (node) {
#ifdef ONIG_DEBUG_MATCH fprintf(stderr,
                                          "NULL_CHECK_END: skip  id:%d, s:%d\n",
                                          (int)param, (int)rq_nvec);
#endif null_check_found : switch (*unique_file++) {
          case OP_JUMP:
          case OP_PUSH:
            unique_file += SIZE_RELADDR;
            break;
          case OP_REPEAT_INC:
          case OP_REPEAT_INC_NG:
          case OP_REPEAT_INC_SG:
          case OP_REPEAT_INC_NG_SG:
            unique_file += SIZE_MEMNUM;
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
        int node;
        GET_MEMNUM_INC(param, unique_file);
        STACK_NULL_CHECK_MEMST(node, param, rq_nvec, a);
        if (node) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END_MEMST: skip  id:%d, s:%d\n", (int)param,
              (int)rq_nvec);
#endif if (-1 == node) goto fail;
          goto null_check_found;
        }
      }
      MOP_OUT;
      continue;
      break;
#endif #ifdef USE_SUBEXP_CALL case OP_NULL_CHECK_END_MEMST_PUSH:
      MOP_IN(OP_NULL_CHECK_END_MEMST_PUSH);
      {
        int node;
        GET_MEMNUM_INC(param, unique_file);
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT
            STACK_NULL_CHECK_MEMST_REC(node, param, rq_nvec, a);
#else STACK_NULL_CHECK_REC(node, param, rq_nvec);
#endif if (node) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END_MEMST_PUSH: skip  id:%d, s:%d\n",
              (int)param, (int)rq_nvec);
#endif if (-1 == node) goto fail;
          goto null_check_found;
        }
        else {
          STACK_PUSH_NULL_CHECK_END(param);
        }
      }
      MOP_OUT;
      continue;
      break;
#endif case OP_JUMP:
      MOP_IN(OP_JUMP);
      GET_RELADDR_INC(gamma, unique_file);
      unique_file += gamma;
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_PUSH:
      MOP_IN(OP_PUSH);
      GET_RELADDR_INC(gamma, unique_file);
      STACK_PUSH_ALT(unique_file + gamma, rq_nvec, success);
      MOP_OUT;
      continue;
      break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_PUSH:
      MOP_IN(OP_STATE_CHECK_PUSH);
      GET_STATE_CHECK_NUM_INC(param, unique_file);
      STATE_CHECK_VAL(max, param);
      if (max)
        goto fail;
      GET_RELADDR_INC(gamma, unique_file);
      STACK_PUSH_ALT_WITH_STATE_CHECK(unique_file + gamma, rq_nvec, success,
                                      param);
      MOP_OUT;
      continue;
      break;
    case OP_STATE_CHECK_PUSH_OR_JUMP:
      MOP_IN(OP_STATE_CHECK_PUSH_OR_JUMP);
      GET_STATE_CHECK_NUM_INC(param, unique_file);
      GET_RELADDR_INC(gamma, unique_file);
      STATE_CHECK_VAL(max, param);
      if (max) {
        unique_file += gamma;
      } else {
        STACK_PUSH_ALT_WITH_STATE_CHECK(unique_file + gamma, rq_nvec, success,
                                        param);
      }
      MOP_OUT;
      continue;
      break;
    case OP_STATE_CHECK:
      MOP_IN(OP_STATE_CHECK);
      GET_STATE_CHECK_NUM_INC(param, unique_file);
      STATE_CHECK_VAL(max, param);
      if (max)
        goto fail;
      STACK_PUSH_STATE_CHECK(rq_nvec, param);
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
      GET_RELADDR_INC(gamma, unique_file);
      if (*rq_nvec == *unique_file && DATA_ENSURE_CHECK1) {
        unique_file++;
        STACK_PUSH_ALT(unique_file + gamma, rq_nvec, success);
        MOP_OUT;
        continue;
      }
      unique_file += (gamma + 1);
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_IF_PEEK_NEXT:
      MOP_IN(OP_PUSH_IF_PEEK_NEXT);
      GET_RELADDR_INC(gamma, unique_file);
      if (*rq_nvec == *unique_file) {
        unique_file++;
        STACK_PUSH_ALT(unique_file + gamma, rq_nvec, success);
        MOP_OUT;
        continue;
      }
      unique_file++;
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT:
      MOP_IN(OP_REPEAT);
      {
        GET_MEMNUM_INC(param, unique_file);
        GET_RELADDR_INC(gamma, unique_file);
        STACK_ENSURE(1);
        l_tcp[param] = GET_STACK_INDEX(compression);
        STACK_PUSH_REPEAT(param, unique_file);
        if (0 == a->repeat_range[param].size_offset) {
          STACK_PUSH_ALT(unique_file + gamma, rq_nvec, success);
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT_NG:
      MOP_IN(OP_REPEAT_NG);
      {
        GET_MEMNUM_INC(param, unique_file);
        GET_RELADDR_INC(gamma, unique_file);
        STACK_ENSURE(1);
        l_tcp[param] = GET_STACK_INDEX(compression);
        STACK_PUSH_REPEAT(param, unique_file);
        if (0 == a->repeat_range[param].size_offset) {
          STACK_PUSH_ALT(unique_file, rq_nvec, success);
          unique_file += gamma;
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT_INC:
      MOP_IN(OP_REPEAT_INC);
      GET_MEMNUM_INC(param, unique_file);
      type = l_tcp[param];
      cmd = STACK_AT(type);
    repeat_inc:
      cmd->u.nc.maxcount++;
      if (a->repeat_range[param].flush <= cmd->u.nc.maxcount) {
      } else if (a->repeat_range[param].size_offset <= cmd->u.nc.maxcount) {
        STACK_PUSH_ALT(unique_file, rq_nvec, success);
        unique_file = STACK_AT(type)->u.nc.flags;
      } else {
        unique_file = cmd->u.nc.flags;
      }
      STACK_PUSH_REPEAT_INC(type);
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_REPEAT_INC_SG:
      MOP_IN(OP_REPEAT_INC_SG);
      GET_MEMNUM_INC(param, unique_file);
      STACK_GET_REPEAT(param, cmd);
      type = GET_STACK_INDEX(cmd);
      goto repeat_inc;
      break;
    case OP_REPEAT_INC_NG:
      MOP_IN(OP_REPEAT_INC_NG);
      GET_MEMNUM_INC(param, unique_file);
      type = l_tcp[param];
      cmd = STACK_AT(type);
    repeat_inc_ng:
      cmd->u.nc.maxcount++;
      if (a->repeat_range[param].flush > cmd->u.nc.maxcount) {
        if (a->repeat_range[param].size_offset <= cmd->u.nc.maxcount) {
          UChar *flags = cmd->u.nc.flags;
          STACK_PUSH_REPEAT_INC(type);
          STACK_PUSH_ALT(flags, rq_nvec, success);
        } else {
          unique_file = cmd->u.nc.flags;
          STACK_PUSH_REPEAT_INC(type);
        }
      } else if (a->repeat_range[param].flush == cmd->u.nc.maxcount) {
        STACK_PUSH_REPEAT_INC(type);
      }
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_REPEAT_INC_NG_SG:
      MOP_IN(OP_REPEAT_INC_NG_SG);
      GET_MEMNUM_INC(param, unique_file);
      STACK_GET_REPEAT(param, cmd);
      type = GET_STACK_INDEX(cmd);
      goto repeat_inc_ng;
      break;
    case OP_PUSH_POS:
      MOP_IN(OP_PUSH_POS);
      STACK_PUSH_POS(rq_nvec, success);
      MOP_OUT;
      continue;
      break;
    case OP_POP_POS:
      MOP_IN(OP_POP_POS);
      {
        STACK_POS_END(cmd);
        rq_nvec = cmd->u.avctx.stride;
        success = cmd->u.avctx.rbin;
      }
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_POS_NOT:
      MOP_IN(OP_PUSH_POS_NOT);
      GET_RELADDR_INC(gamma, unique_file);
      STACK_PUSH_POS_NOT(unique_file + gamma, rq_nvec, success);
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
      GET_LENGTH_INC(csum, unique_file);
      rq_nvec = (UChar *)ONIGENC_STEP_BACK(msg, version, rq_nvec, (int)csum);
      if (IS_NULL(rq_nvec))
        goto fail;
      success = (UChar *)onigenc_get_prev_char_head(msg, version, rq_nvec);
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_LOOK_BEHIND_NOT:
      MOP_IN(OP_PUSH_LOOK_BEHIND_NOT);
      GET_RELADDR_INC(gamma, unique_file);
      GET_LENGTH_INC(csum, unique_file);
      columns = (UChar *)ONIGENC_STEP_BACK(msg, version, rq_nvec, (int)csum);
      if (IS_NULL(columns)) {
        unique_file += gamma;
      } else {
        STACK_PUSH_LOOK_BEHIND_NOT(unique_file + gamma, rq_nvec, success);
        rq_nvec = columns;
        success = (UChar *)onigenc_get_prev_char_head(msg, version, rq_nvec);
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
      GET_ABSADDR_INC(gamma, unique_file);
      STACK_PUSH_CALL_FRAME(unique_file);
      unique_file = a->unique_file + gamma;
      MOP_OUT;
      continue;
      break;
    case OP_RETURN:
      MOP_IN(OP_RETURN);
      STACK_RETURN(unique_file);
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
      unique_file = compression->u.avctx.flags;
      rq_nvec = compression->u.avctx.stride;
      success = compression->u.avctx.rbin;
#ifdef USE_COMBINATION_EXPLOSION_CHECK if (0 !=
                                                 compression->u.avctx.header) {
        compression->type = STK_STATE_CHECK_MARK;
        compression++;
      }
#endif MOP_OUT;
      continue;
      break;
    default:
      goto bytecode_error;
    }
    success = key;
  }
finish:
  STACK_SAVE;
  return chunk;
#ifdef ONIG_DEBUG stack_error : STACK_SAVE;
  return ONIGERR_STACK_BUG;
#endif bytecode_error : STACK_SAVE;
  return ONIGERR_UNDEFINED_BYTECODE;
unexpected_bytecode_error:
  STACK_SAVE;
  return ONIGERR_UNEXPECTED_BYTECODE;
}