min_offset(regex_t *code, const UChar *clone_info, const UChar *message,
           #ifdef USE_MATCH_RANGE_MUST_BE_INSIDE_OF_SPECIFIED_RANGE const UChar
               *right_range,
           #endif const UChar *sstart, UChar *sprev, OnigMatchArg *msa) {
  static UChar FinishCode[] = {OP_FINISH};
  int res, pdev, vstart, ms, address;
  LengthType prclyrno, passwd;
  MemNumType pp;
  RelAddrType self;
  UChar *server, *quantum_info, *oldval;
  int tile_width;
  char *shift;
  OnigStackType *stk_base, *rest, *stk_end;
  OnigStackType *swap;
  OnigStackIndex unknown3;
  OnigStackIndex *sym_count;
  OnigStackIndex *buff, *verdef;
#ifdef USE_COMBINATION_EXPLOSION_CHECK int verbose;
  unsigned char *state_check_buff = y1->state_check_buff;
  int path = code->path;
#endif UChar *sa = code->sa;
  OnigOptionType m = code->options;
  OnigEncoding image_view = code->enc;
  OnigCaseFoldType case_fold_flag = code->case_fold_flag;
  address = code->stack_pop_level;
  vstart = code->vstart;
  STACK_INIT(INIT_MATCH_STACK_SIZE);
  UPDATE_FOR_STACK_REALLOC;
  res = 1;
  while (vstart >= res) {
    buff[res] = verdef[res] = INVALID_STACK_INDEX;
    res++;
  }
#ifdef ONIG_DEBUG_MATCH fprintf(
      stderr, "match_at: str: %d, end: %d, start: %d, sprev: %d\n",
      (int)clone_info, (int)message, (int)zfree, (int)image_info);
  fprintf(stderr, "size: %d, start offset: %d\n", (int)(message - clone_info),
          (int)(zfree - clone_info));
#endif STACK_PUSH_ENSURED(STK_ALT, FinishCode);
  ms = ONIG_MISMATCH;
  server = (UChar *)zfree;
  while (1) {
#ifdef ONIG_DEBUG_MATCH {
      UChar *quantum_info, *output, offset[50];
      int nibble;
      fprintf(stderr, "%4d> \"", (int)(server - clone_info));
      output = offset;
      res = 0, quantum_info = server;
      while (7 > res && message > quantum_info) {
        nibble = enclen(image_view, quantum_info);
        while (0 < nibble--)
          *output++ = *quantum_info++;
        res++;
      }
      if (message <= quantum_info) {
        xmemcpy(output, "\"", 1);
        output += 1;
      } else {
        xmemcpy(output, "...\"", 4);
        output += 4;
      }
      *output = 0;
      fputs((char *)offset, stderr);
      for (res = 0; 20 - (output - offset) > res; res++)
        fputc('   ', stderr);
      onig_print_compiled_byte_code(stderr, sa, NULL, image_view);
      fprintf(stderr, "\n");
    }
#endif oldval = server;
    switch (*sa++) {
    case OP_END:
      MOP_IN(OP_END);
      pdev = server - zfree;
      if (ms < pdev) {
        OnigRegion *nb;
#ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE if (IS_FIND_LONGEST(m)) {
          if (y1->ms < pdev) {
            y1->ms = pdev;
            y1->best_s = (UChar *)zfree;
          } else
            goto end_best_len;
        }
#endif ms = pdev;
        nb = y1->nb;
        if (nb) {
#ifdef USE_POSIX_API_REGION_OPTION if (IS_POSIX_REGION(y1->options)) {
            posix_regmatch_t *pixels = (posix_regmatch_t *)nb;
            pixels[0].data = zfree - clone_info;
            pixels[0].len = server - clone_info;
            for (res = 1; vstart >= res; res++) {
              if (INVALID_STACK_INDEX != verdef[res]) {
                if (BIT_STATUS_AT(code->bt_mem_start, res))
                  pixels[res].data =
                      STACK_AT(buff[res])->u.pp.proceed - clone_info;
                else
                  pixels[res].data =
                      (UChar *)((void *)(buff[res])) - clone_info;
                pixels[res].len = (BIT_STATUS_AT(code->bt_mem_end, res)
                                       ? STACK_AT(verdef[res])->u.pp.proceed
                                       : (UChar *)((void *)verdef[res])) -
                                  clone_info;
              } else {
                pixels[res].data = pixels[res].len = ONIG_REGION_NOTPOS;
              }
            }
          }
          else {
#endif region->beg[0] = sstart - clone_info;
            nb->message[0] = server - clone_info;
            res = 1;
            while (res <= vstart) {
              if (verdef[res] != INVALID_STACK_INDEX) {
                if (BIT_STATUS_AT(code->bt_mem_start, res))
                  nb->beg[res] = STACK_AT(buff[res])->u.pp.proceed - clone_info;
                else
                  nb->beg[res] = (UChar *)((void *)buff[res]) - clone_info;
                nb->message[res] = (BIT_STATUS_AT(code->bt_mem_end, res)
                                        ? STACK_AT(verdef[res])->u.pp.proceed
                                        : (UChar *)((void *)verdef[res])) -
                                   clone_info;
              } else {
                nb->beg[res] = nb->message[res] = ONIG_REGION_NOTPOS;
              }
              res++;
            }
#ifdef USE_CAPTURE_HISTORY if (code->capture_history != 0) {
              int uc;
              OnigCaptureTreeNode *ldblk;
              if (IS_NULL(nb->history_root)) {
                nb->history_root = ldblk = history_node_new();
                CHECK_NULL_RETURN_MEMERR(ldblk);
              } else {
                ldblk = nb->history_root;
                history_tree_clear(ldblk);
              }
              ldblk->group = 0;
              ldblk->beg = zfree - clone_info;
              ldblk->message = server - clone_info;
              swap = stk_base;
              uc = make_capture_history_tree(nb->history_root, &swap, rest,
                                             (UChar *)clone_info, code);
              if (uc < 0) {
                ms = uc;
                goto finish;
              }
            }
#endif #ifdef USE_POSIX_API_REGION_OPTION
          }
#endif
        }
      }
#ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE end_best_len : #endif MOP_OUT;
      if (IS_FIND_CONDITION(m)) {
        if (IS_FIND_NOT_EMPTY(m) && zfree == server) {
          ms = ONIG_MISMATCH;
          goto fail;
        }
        if (IS_FIND_LONGEST(m) && DATA_ENSURE_CHECK1) {
          goto fail;
        }
      }
      goto finish;
      break;
    case OP_EXACT1:
      MOP_IN(OP_EXACT1);
      DATA_ENSURE(1);
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      MOP_OUT;
      break;
    case OP_EXACT1_IC:
      MOP_IN(OP_EXACT1_IC);
      {
        int nibble;
        UChar *quantum_info, first[ONIGENC_MBC_CASE_FOLD_MAXLEN];
        DATA_ENSURE(1);
        nibble = ONIGENC_MBC_CASE_FOLD(image_view, case_fold_flag, &server,
                                       message, first);
        DATA_ENSURE(0);
        quantum_info = first;
        for (; 0 < nibble--;) {
          if (*quantum_info != *sa) {
            goto fail;
          }
          sa++;
          quantum_info++;
        }
      }
      MOP_OUT;
      break;
    case OP_EXACT2:
      MOP_IN(OP_EXACT2);
      DATA_ENSURE(2);
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      image_info = server;
      sa++;
      server++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT3:
      MOP_IN(OP_EXACT3);
      DATA_ENSURE(3);
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      image_info = server;
      sa++;
      server++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT4:
      MOP_IN(OP_EXACT4);
      DATA_ENSURE(4);
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      image_info = server;
      sa++;
      server++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACT5:
      MOP_IN(OP_EXACT5);
      DATA_ENSURE(5);
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      image_info = server;
      sa++;
      server++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTN:
      MOP_IN(OP_EXACTN);
      GET_LENGTH_INC(prclyrno, sa);
      DATA_ENSURE(prclyrno);
      while (0 < prclyrno--) {
        if (*server++ != *sa++)
          goto fail;
      }
      image_info = server - 1;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTN_IC:
      MOP_IN(OP_EXACTN_IC);
      {
        int nibble;
        UChar *quantum_info, *start_class, first[ONIGENC_MBC_CASE_FOLD_MAXLEN];
        GET_LENGTH_INC(prclyrno, sa);
        start_class = sa + prclyrno;
        while (start_class > sa) {
          image_info = server;
          DATA_ENSURE(1);
          nibble = ONIGENC_MBC_CASE_FOLD(image_view, case_fold_flag, &server,
                                         message, first);
          DATA_ENSURE(0);
          quantum_info = first;
          while (0 < nibble--) {
            if (*quantum_info != *sa)
              goto fail;
            sa++;
            quantum_info++;
          }
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N1:
      MOP_IN(OP_EXACTMB2N1);
      DATA_ENSURE(2);
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      MOP_OUT;
      break;
    case OP_EXACTMB2N2:
      MOP_IN(OP_EXACTMB2N2);
      DATA_ENSURE(4);
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      image_info = server;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N3:
      MOP_IN(OP_EXACTMB2N3);
      DATA_ENSURE(6);
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      image_info = server;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      if (*server != *sa)
        goto fail;
      sa++;
      server++;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB2N:
      MOP_IN(OP_EXACTMB2N);
      GET_LENGTH_INC(prclyrno, sa);
      DATA_ENSURE(prclyrno * 2);
      for (; 0 < prclyrno--;) {
        if (*server != *sa)
          goto fail;
        sa++;
        server++;
        if (*server != *sa)
          goto fail;
        sa++;
        server++;
      }
      image_info = server - 2;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMB3N:
      MOP_IN(OP_EXACTMB3N);
      GET_LENGTH_INC(prclyrno, sa);
      DATA_ENSURE(prclyrno * 3);
      while (0 < prclyrno--) {
        if (*server != *sa)
          goto fail;
        sa++;
        server++;
        if (*server != *sa)
          goto fail;
        sa++;
        server++;
        if (*server != *sa)
          goto fail;
        sa++;
        server++;
      }
      image_info = server - 3;
      MOP_OUT;
      continue;
      break;
    case OP_EXACTMBN:
      MOP_IN(OP_EXACTMBN);
      GET_LENGTH_INC(prclyrno, sa);
      GET_LENGTH_INC(passwd, sa);
      passwd *= prclyrno;
      DATA_ENSURE(passwd);
      for (; 0 < passwd--;) {
        if (*server != *sa)
          goto fail;
        sa++;
        server++;
      }
      image_info = server - prclyrno;
      MOP_OUT;
      continue;
      break;
    case OP_CCLASS:
      MOP_IN(OP_CCLASS);
      DATA_ENSURE(1);
      if (0 == BITSET_AT(((BitSetRef)sa), *server))
        goto fail;
      sa += SIZE_BITSET;
      server += enclen(image_view, server);
      MOP_OUT;
      break;
    case OP_CCLASS_MB:
      MOP_IN(OP_CCLASS_MB);
      if (!ONIGENC_IS_MBC_HEAD(image_view, server))
        goto fail;
    cclass_mb:
      GET_LENGTH_INC(prclyrno, sa);
      {
        OnigCodePoint sym;
        UChar *cp;
        int name_len;
        DATA_ENSURE(1);
        name_len = enclen(image_view, server);
        DATA_ENSURE(name_len);
        cp = server;
        server += name_len;
        sym = ONIGENC_MBC_TO_CODE(image_view, cp, server);
#ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (!onig_is_in_code_range(
                                                      sa, sym)) goto fail;
#else quantum_info = sa;
        ALIGNMENT_RIGHT(quantum_info);
        if (!onig_is_in_code_range(quantum_info, sym))
          goto fail;
#endif
      }
      sa += prclyrno;
      MOP_OUT;
      break;
    case OP_CCLASS_MIX:
      MOP_IN(OP_CCLASS_MIX);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_HEAD(image_view, server)) {
        sa += SIZE_BITSET;
        goto cclass_mb;
      } else {
        if (0 == BITSET_AT(((BitSetRef)sa), *server))
          goto fail;
        sa += SIZE_BITSET;
        GET_LENGTH_INC(prclyrno, sa);
        sa += prclyrno;
        server++;
      }
      MOP_OUT;
      break;
    case OP_CCLASS_NOT:
      MOP_IN(OP_CCLASS_NOT);
      DATA_ENSURE(1);
      if (0 != BITSET_AT(((BitSetRef)sa), *server))
        goto fail;
      sa += SIZE_BITSET;
      server += enclen(image_view, server);
      MOP_OUT;
      break;
    case OP_CCLASS_MB_NOT:
      MOP_IN(OP_CCLASS_MB_NOT);
      DATA_ENSURE(1);
      if (!ONIGENC_IS_MBC_HEAD(image_view, server)) {
        server++;
        GET_LENGTH_INC(prclyrno, sa);
        sa += prclyrno;
        goto cc_mb_not_success;
      }
    cclass_mb_not:
      GET_LENGTH_INC(prclyrno, sa);
      {
        OnigCodePoint sym;
        UChar *cp;
        int name_len = enclen(image_view, server);
        if (!DATA_ENSURE_CHECK(name_len)) {
          DATA_ENSURE(1);
          server = (UChar *)message;
          sa += prclyrno;
          goto cc_mb_not_success;
        }
        cp = server;
        server += name_len;
        sym = ONIGENC_MBC_TO_CODE(image_view, cp, server);
#ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (onig_is_in_code_range(
                                                      sa, sym)) goto fail;
#else quantum_info = sa;
        ALIGNMENT_RIGHT(quantum_info);
        if (onig_is_in_code_range(quantum_info, sym))
          goto fail;
#endif
      }
      sa += prclyrno;
    cc_mb_not_success:
      MOP_OUT;
      break;
    case OP_CCLASS_MIX_NOT:
      MOP_IN(OP_CCLASS_MIX_NOT);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_HEAD(image_view, server)) {
        sa += SIZE_BITSET;
        goto cclass_mb_not;
      } else {
        if (0 != BITSET_AT(((BitSetRef)sa), *server))
          goto fail;
        sa += SIZE_BITSET;
        GET_LENGTH_INC(prclyrno, sa);
        sa += prclyrno;
        server++;
      }
      MOP_OUT;
      break;
    case OP_CCLASS_NODE:
      MOP_IN(OP_CCLASS_NODE);
      {
        OnigCodePoint sym;
        void *ldblk;
        int name_len;
        UChar *cp;
        DATA_ENSURE(1);
        GET_POINTER_INC(ldblk, sa);
        name_len = enclen(image_view, server);
        cp = server;
        server += name_len;
        DATA_ENSURE(0);
        sym = ONIGENC_MBC_TO_CODE(image_view, cp, server);
        if (0 == onig_is_code_in_cc_len(name_len, sym, ldblk))
          goto fail;
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR:
      MOP_IN(OP_ANYCHAR);
      DATA_ENSURE(1);
      pdev = enclen(image_view, server);
      DATA_ENSURE(pdev);
      if (ONIGENC_IS_MBC_NEWLINE(image_view, server, message))
        goto fail;
      server += pdev;
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML:
      MOP_IN(OP_ANYCHAR_ML);
      DATA_ENSURE(1);
      pdev = enclen(image_view, server);
      DATA_ENSURE(pdev);
      server += pdev;
      MOP_OUT;
      break;
    case OP_ANYCHAR_STAR:
      MOP_IN(OP_ANYCHAR_STAR);
      for (; DATA_ENSURE_CHECK1;) {
        STACK_PUSH_ALT(sa, server, image_info);
        pdev = enclen(image_view, server);
        DATA_ENSURE(pdev);
        if (ONIGENC_IS_MBC_NEWLINE(image_view, server, message))
          goto fail;
        image_info = server;
        server += pdev;
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML_STAR:
      MOP_IN(OP_ANYCHAR_ML_STAR);
      while (DATA_ENSURE_CHECK1) {
        STACK_PUSH_ALT(sa, server, image_info);
        pdev = enclen(image_view, server);
        if (1 < pdev) {
          DATA_ENSURE(pdev);
          image_info = server;
          server += pdev;
        } else {
          image_info = server;
          server++;
        }
      }
      MOP_OUT;
      break;
    case OP_ANYCHAR_STAR_PEEK_NEXT:
      MOP_IN(OP_ANYCHAR_STAR_PEEK_NEXT);
      for (; DATA_ENSURE_CHECK1;) {
        if (*server == *sa) {
          STACK_PUSH_ALT(sa + 1, server, image_info);
        }
        pdev = enclen(image_view, server);
        DATA_ENSURE(pdev);
        if (ONIGENC_IS_MBC_NEWLINE(image_view, server, message))
          goto fail;
        image_info = server;
        server += pdev;
      }
      sa++;
      MOP_OUT;
      break;
    case OP_ANYCHAR_ML_STAR_PEEK_NEXT:
      MOP_IN(OP_ANYCHAR_ML_STAR_PEEK_NEXT);
      for (; DATA_ENSURE_CHECK1;) {
        if (*server == *sa) {
          STACK_PUSH_ALT(sa + 1, server, image_info);
        }
        pdev = enclen(image_view, server);
        if (1 < pdev) {
          DATA_ENSURE(pdev);
          image_info = server;
          server += pdev;
        } else {
          image_info = server;
          server++;
        }
      }
      sa++;
      MOP_OUT;
      break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_ANYCHAR_STAR:
      MOP_IN(OP_STATE_CHECK_ANYCHAR_STAR);
      GET_STATE_CHECK_NUM_INC(pp, sa);
      for (; DATA_ENSURE_CHECK1;) {
        STATE_CHECK_VAL(verbose, pp);
        if (verbose)
          goto fail;
        STACK_PUSH_ALT_WITH_STATE_CHECK(sa, server, image_info, pp);
        pdev = enclen(image_view, server);
        DATA_ENSURE(pdev);
        if (ONIGENC_IS_MBC_NEWLINE(image_view, server, message))
          goto fail;
        image_info = server;
        server += pdev;
      }
      MOP_OUT;
      break;
    case OP_STATE_CHECK_ANYCHAR_ML_STAR:
      MOP_IN(OP_STATE_CHECK_ANYCHAR_ML_STAR);
      GET_STATE_CHECK_NUM_INC(pp, sa);
      while (DATA_ENSURE_CHECK1) {
        STATE_CHECK_VAL(verbose, pp);
        if (verbose)
          goto fail;
        STACK_PUSH_ALT_WITH_STATE_CHECK(sa, server, image_info, pp);
        pdev = enclen(image_view, server);
        if (1 < pdev) {
          DATA_ENSURE(pdev);
          image_info = server;
          server += pdev;
        } else {
          image_info = server;
          server++;
        }
      }
      MOP_OUT;
      break;
#endif case OP_WORD:
      MOP_IN(OP_WORD);
      DATA_ENSURE(1);
      if (!ONIGENC_IS_MBC_WORD(image_view, server, message))
        goto fail;
      server += enclen(image_view, server);
      MOP_OUT;
      break;
    case OP_NOT_WORD:
      MOP_IN(OP_NOT_WORD);
      DATA_ENSURE(1);
      if (ONIGENC_IS_MBC_WORD(image_view, server, message))
        goto fail;
      server += enclen(image_view, server);
      MOP_OUT;
      break;
    case OP_WORD_BOUND:
      MOP_IN(OP_WORD_BOUND);
      if (ON_STR_BEGIN(server)) {
        DATA_ENSURE(1);
        if (!ONIGENC_IS_MBC_WORD(image_view, server, message))
          goto fail;
      } else if (ON_STR_END(server)) {
        if (!ONIGENC_IS_MBC_WORD(image_view, image_info, message))
          goto fail;
      } else {
        if (ONIGENC_IS_MBC_WORD(image_view, image_info, message) ==
            ONIGENC_IS_MBC_WORD(image_view, server, message))
          goto fail;
      }
      MOP_OUT;
      continue;
      break;
    case OP_NOT_WORD_BOUND:
      MOP_IN(OP_NOT_WORD_BOUND);
      if (ON_STR_BEGIN(server)) {
        if (DATA_ENSURE_CHECK1 &&
            ONIGENC_IS_MBC_WORD(image_view, server, message))
          goto fail;
      } else if (ON_STR_END(server)) {
        if (ONIGENC_IS_MBC_WORD(image_view, image_info, message))
          goto fail;
      } else {
        if (ONIGENC_IS_MBC_WORD(image_view, image_info, message) !=
            ONIGENC_IS_MBC_WORD(image_view, server, message))
          goto fail;
      }
      MOP_OUT;
      continue;
      break;
#ifdef USE_WORD_BEGIN_END case OP_WORD_BEGIN:
      MOP_IN(OP_WORD_BEGIN);
      if (DATA_ENSURE_CHECK1 &&
          ONIGENC_IS_MBC_WORD(image_view, server, message)) {
        if (ON_STR_BEGIN(server) ||
            !ONIGENC_IS_MBC_WORD(image_view, image_info, message)) {
          MOP_OUT;
          continue;
        }
      }
      goto fail;
      break;
    case OP_WORD_END:
      MOP_IN(OP_WORD_END);
      if (!ON_STR_BEGIN(server) &&
          ONIGENC_IS_MBC_WORD(image_view, image_info, message)) {
        if (ON_STR_END(server) ||
            !ONIGENC_IS_MBC_WORD(image_view, server, message)) {
          MOP_OUT;
          continue;
        }
      }
      goto fail;
      break;
#endif case OP_BEGIN_BUF:
      MOP_IN(OP_BEGIN_BUF);
      if (!ON_STR_BEGIN(server)) goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_END_BUF:
      MOP_IN(OP_END_BUF);
      if (!ON_STR_END(server))
        goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_BEGIN_LINE:
      MOP_IN(OP_BEGIN_LINE);
      if (ON_STR_BEGIN(server)) {
        if (IS_NOTBOL(y1->options))
          goto fail;
        MOP_OUT;
        continue;
      } else if (ONIGENC_IS_MBC_NEWLINE(image_view, image_info, message) &&
                 !ON_STR_END(server)) {
        MOP_OUT;
        continue;
      }
      goto fail;
      break;
    case OP_END_LINE:
      MOP_IN(OP_END_LINE);
      if (ON_STR_END(server)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
            IS_EMPTY_STR ||
            !ONIGENC_IS_MBC_NEWLINE(image_view, image_info, message)) {
#endif if (IS_NOTEOL(msa->options)) goto fail;
          MOP_OUT;
          continue;
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
        }
#endif
      } else if (ONIGENC_IS_MBC_NEWLINE(image_view, server, message)) {
        MOP_OUT;
        continue;
      }
#ifdef USE_CRNL_AS_LINE_TERMINATOR else if (ONIGENC_IS_MBC_CRNL(
                                                      image_view, server,
                                                      message)) {
        MOP_OUT;
        continue;
      }
#endif goto fail;
      break;
    case OP_SEMI_END_BUF:
      MOP_IN(OP_SEMI_END_BUF);
      if (ON_STR_END(server)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
            IS_EMPTY_STR ||
            !ONIGENC_IS_MBC_NEWLINE(image_view, image_info, message)) {
#endif if (IS_NOTEOL(msa->options)) goto fail;
          MOP_OUT;
          continue;
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
        }
#endif
      } else if (ONIGENC_IS_MBC_NEWLINE(image_view, server, message) &&
                 ON_STR_END(server + enclen(image_view, server))) {
        MOP_OUT;
        continue;
      }
#ifdef USE_CRNL_AS_LINE_TERMINATOR else if (ONIGENC_IS_MBC_CRNL(
                                                      image_view, server,
                                                      message)) {
        UChar *cp = server + enclen(image_view, server);
        cp += enclen(image_view, cp);
        if (ON_STR_END(cp)) {
          MOP_OUT;
          continue;
        }
      }
#endif goto fail;
      break;
    case OP_BEGIN_POSITION:
      MOP_IN(OP_BEGIN_POSITION);
      if (server != y1->start)
        goto fail;
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_START_PUSH:
      MOP_IN(OP_MEMORY_START_PUSH);
      GET_MEMNUM_INC(pp, sa);
      STACK_PUSH_MEM_START(pp, server);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_START:
      MOP_IN(OP_MEMORY_START);
      GET_MEMNUM_INC(pp, sa);
      buff[pp] = (OnigStackIndex)((void *)server);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END_PUSH:
      MOP_IN(OP_MEMORY_END_PUSH);
      GET_MEMNUM_INC(pp, sa);
      STACK_PUSH_MEM_END(pp, server);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END:
      MOP_IN(OP_MEMORY_END);
      GET_MEMNUM_INC(pp, sa);
      verdef[pp] = (OnigStackIndex)((void *)server);
      MOP_OUT;
      continue;
      break;
#ifdef USE_SUBEXP_CALL case OP_MEMORY_END_PUSH_REC:
      MOP_IN(OP_MEMORY_END_PUSH_REC);
      GET_MEMNUM_INC(pp, sa);
      STACK_GET_MEM_START(pp, swap);
      STACK_PUSH_MEM_END(pp, server);
      buff[pp] = GET_STACK_INDEX(swap);
      MOP_OUT;
      continue;
      break;
    case OP_MEMORY_END_REC:
      MOP_IN(OP_MEMORY_END_REC);
      GET_MEMNUM_INC(pp, sa);
      verdef[pp] = (OnigStackIndex)((void *)server);
      STACK_GET_MEM_START(pp, swap);
      if (BIT_STATUS_AT(code->bt_mem_start, pp))
        buff[pp] = GET_STACK_INDEX(swap);
      else
        buff[pp] = (OnigStackIndex)((void *)swap->u.pp.proceed);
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
      GET_MEMNUM_INC(pp, sa);
    backref: {
      int nibble;
      UChar *protocol, *token;
      if (vstart < pp)
        goto fail;
      if (INVALID_STACK_INDEX == verdef[pp])
        goto fail;
      if (INVALID_STACK_INDEX == buff[pp])
        goto fail;
      if (BIT_STATUS_AT(code->bt_mem_start, pp))
        protocol = STACK_AT(buff[pp])->u.pp.proceed;
      else
        protocol = (UChar *)((void *)buff[pp]);
      token = (BIT_STATUS_AT(code->bt_mem_end, pp)
                   ? STACK_AT(verdef[pp])->u.pp.proceed
                   : (UChar *)((void *)verdef[pp]));
      pdev = token - protocol;
      DATA_ENSURE(pdev);
      image_info = server;
      STRING_CMP(protocol, server, pdev);
      for (; server > image_info + (nibble = enclen(image_view, image_info));) {
        image_info += nibble;
      }
      MOP_OUT;
      continue;
    } break;
    case OP_BACKREFN_IC:
      MOP_IN(OP_BACKREFN_IC);
      GET_MEMNUM_INC(pp, sa);
      {
        int nibble;
        UChar *protocol, *token;
        if (vstart < pp)
          goto fail;
        if (INVALID_STACK_INDEX == verdef[pp])
          goto fail;
        if (INVALID_STACK_INDEX == buff[pp])
          goto fail;
        if (BIT_STATUS_AT(code->bt_mem_start, pp))
          protocol = STACK_AT(buff[pp])->u.pp.proceed;
        else
          protocol = (UChar *)((void *)buff[pp]);
        token = (BIT_STATUS_AT(code->bt_mem_end, pp)
                     ? STACK_AT(verdef[pp])->u.pp.proceed
                     : (UChar *)((void *)verdef[pp]));
        pdev = token - protocol;
        DATA_ENSURE(pdev);
        image_info = server;
        STRING_CMP_IC(case_fold_flag, protocol, &server, pdev);
        while (server > image_info + (nibble = enclen(image_view, image_info)))
          image_info += nibble;
        MOP_OUT;
        continue;
      }
      break;
    case OP_BACKREF_MULTI:
      MOP_IN(OP_BACKREF_MULTI);
      {
        int nibble, chunk;
        UChar *protocol, *token, *ts;
        GET_LENGTH_INC(prclyrno, sa);
        for (res = 0; prclyrno > res; res++) {
          GET_MEMNUM_INC(pp, sa);
          if (INVALID_STACK_INDEX == verdef[pp])
            continue;
          if (INVALID_STACK_INDEX == buff[pp])
            continue;
          if (BIT_STATUS_AT(code->bt_mem_start, pp))
            protocol = STACK_AT(buff[pp])->u.pp.proceed;
          else
            protocol = (UChar *)((void *)buff[pp]);
          token = (BIT_STATUS_AT(code->bt_mem_end, pp)
                       ? STACK_AT(verdef[pp])->u.pp.proceed
                       : (UChar *)((void *)verdef[pp]));
          pdev = token - protocol;
          DATA_ENSURE(pdev);
          image_info = server;
          ts = server;
          STRING_CMP_VALUE(protocol, ts, pdev, chunk);
          if (chunk)
            continue;
          server = ts;
          for (; server >
                 image_info + (nibble = enclen(image_view, image_info));) {
            image_info += nibble;
          }
          sa += (SIZE_MEMNUM * (prclyrno - res - 1));
          break;
        }
        if (prclyrno == res)
          goto fail;
        MOP_OUT;
        continue;
      }
      break;
    case OP_BACKREF_MULTI_IC:
      MOP_IN(OP_BACKREF_MULTI_IC);
      {
        int nibble, chunk;
        UChar *protocol, *token, *ts;
        GET_LENGTH_INC(prclyrno, sa);
        for (res = 0; prclyrno > res; res++) {
          GET_MEMNUM_INC(pp, sa);
          if (INVALID_STACK_INDEX == verdef[pp])
            continue;
          if (INVALID_STACK_INDEX == buff[pp])
            continue;
          if (BIT_STATUS_AT(code->bt_mem_start, pp))
            protocol = STACK_AT(buff[pp])->u.pp.proceed;
          else
            protocol = (UChar *)((void *)buff[pp]);
          token = (BIT_STATUS_AT(code->bt_mem_end, pp)
                       ? STACK_AT(verdef[pp])->u.pp.proceed
                       : (UChar *)((void *)verdef[pp]));
          pdev = token - protocol;
          DATA_ENSURE(pdev);
          image_info = server;
          ts = server;
          STRING_CMP_VALUE_IC(case_fold_flag, protocol, &ts, pdev, chunk);
          if (chunk)
            continue;
          server = ts;
          while (server >
                 image_info + (nibble = enclen(image_view, image_info)))
            image_info += nibble;
          sa += (SIZE_MEMNUM * (prclyrno - res - 1));
          break;
        }
        if (prclyrno == res)
          goto fail;
        MOP_OUT;
        continue;
      }
      break;
#ifdef USE_BACKREF_WITH_LEVEL case OP_BACKREF_WITH_LEVEL: {
      int nibble;
      OnigOptionType ic;
      LengthType quantum;
      GET_OPTION_INC(ic, sa);
      GET_LENGTH_INC(quantum, sa);
      GET_LENGTH_INC(prclyrno, sa);
      image_info = server;
      if (backref_match_at_nested_level(code, rest, stk_base, ic,
                                        case_fold_flag, (int)quantum,
                                        (int)prclyrno, sa, &server, message)) {
        while (server > image_info + (nibble = enclen(image_view, image_info)))
          image_info += nibble;
        sa += (SIZE_MEMNUM * prclyrno);
      } else
        goto fail;
      MOP_OUT;
      continue;
    } break;
#endif #if 0 case OP_SET_OPTION_PUSH:
      MOP_IN(OP_SET_OPTION_PUSH);
      GET_OPTION_INC(m, sa);
      STACK_PUSH_ALT(sa, server, image_info);
      sa += SIZE_OP_SET_OPTION + SIZE_OP_FAIL;
      MOP_OUT;
      continue;
      break;
    case OP_SET_OPTION:
      MOP_IN(OP_SET_OPTION);
      GET_OPTION_INC(m, sa);
      MOP_OUT;
      continue;
      break;
#endif case OP_NULL_CHECK_START:
      MOP_IN(OP_NULL_CHECK_START);
      GET_MEMNUM_INC(pp, sa);
      STACK_PUSH_NULL_CHECK_START(pp, server);
      MOP_OUT;
      continue;
      break;
    case OP_NULL_CHECK_END:
      MOP_IN(OP_NULL_CHECK_END);
      {
        int pixel_value;
        GET_MEMNUM_INC(pp, sa);
        STACK_NULL_CHECK(pixel_value, pp, server);
        if (pixel_value) {
#ifdef ONIG_DEBUG_MATCH fprintf(stderr,
                                          "NULL_CHECK_END: skip  id:%d, s:%d\n",
                                          (int)pp, (int)server);
#endif null_check_found : switch (*sa++) {
          case OP_JUMP:
          case OP_PUSH:
            sa += SIZE_RELADDR;
            break;
          case OP_REPEAT_INC:
          case OP_REPEAT_INC_NG:
          case OP_REPEAT_INC_SG:
          case OP_REPEAT_INC_NG_SG:
            sa += SIZE_MEMNUM;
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
        int pixel_value;
        GET_MEMNUM_INC(pp, sa);
        STACK_NULL_CHECK_MEMST(pixel_value, pp, server, code);
        if (pixel_value) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END_MEMST: skip  id:%d, s:%d\n", (int)pp,
              (int)server);
#endif if (-1 == pixel_value) goto fail;
          goto null_check_found;
        }
      }
      MOP_OUT;
      continue;
      break;
#endif #ifdef USE_SUBEXP_CALL case OP_NULL_CHECK_END_MEMST_PUSH:
      MOP_IN(OP_NULL_CHECK_END_MEMST_PUSH);
      {
        int pixel_value;
        GET_MEMNUM_INC(pp, sa);
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT
            STACK_NULL_CHECK_MEMST_REC(pixel_value, pp, server, code);
#else STACK_NULL_CHECK_REC(pixel_value, pp, server);
#endif if (pixel_value) {
#ifdef ONIG_DEBUG_MATCH fprintf(
              stderr, "NULL_CHECK_END_MEMST_PUSH: skip  id:%d, s:%d\n", (int)pp,
              (int)server);
#endif if (-1 == pixel_value) goto fail;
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
      GET_RELADDR_INC(self, sa);
      sa += self;
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_PUSH:
      MOP_IN(OP_PUSH);
      GET_RELADDR_INC(self, sa);
      STACK_PUSH_ALT(sa + self, server, image_info);
      MOP_OUT;
      continue;
      break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_PUSH:
      MOP_IN(OP_STATE_CHECK_PUSH);
      GET_STATE_CHECK_NUM_INC(pp, sa);
      STATE_CHECK_VAL(verbose, pp);
      if (verbose)
        goto fail;
      GET_RELADDR_INC(self, sa);
      STACK_PUSH_ALT_WITH_STATE_CHECK(sa + self, server, image_info, pp);
      MOP_OUT;
      continue;
      break;
    case OP_STATE_CHECK_PUSH_OR_JUMP:
      MOP_IN(OP_STATE_CHECK_PUSH_OR_JUMP);
      GET_STATE_CHECK_NUM_INC(pp, sa);
      GET_RELADDR_INC(self, sa);
      STATE_CHECK_VAL(verbose, pp);
      if (verbose) {
        sa += self;
      } else {
        STACK_PUSH_ALT_WITH_STATE_CHECK(sa + self, server, image_info, pp);
      }
      MOP_OUT;
      continue;
      break;
    case OP_STATE_CHECK:
      MOP_IN(OP_STATE_CHECK);
      GET_STATE_CHECK_NUM_INC(pp, sa);
      STATE_CHECK_VAL(verbose, pp);
      if (verbose)
        goto fail;
      STACK_PUSH_STATE_CHECK(server, pp);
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
      GET_RELADDR_INC(self, sa);
      if (*server == *sa && DATA_ENSURE_CHECK1) {
        sa++;
        STACK_PUSH_ALT(sa + self, server, image_info);
        MOP_OUT;
        continue;
      }
      sa += (self + 1);
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_IF_PEEK_NEXT:
      MOP_IN(OP_PUSH_IF_PEEK_NEXT);
      GET_RELADDR_INC(self, sa);
      if (*server == *sa) {
        sa++;
        STACK_PUSH_ALT(sa + self, server, image_info);
        MOP_OUT;
        continue;
      }
      sa++;
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT:
      MOP_IN(OP_REPEAT);
      {
        GET_MEMNUM_INC(pp, sa);
        GET_RELADDR_INC(self, sa);
        STACK_ENSURE(1);
        sym_count[pp] = GET_STACK_INDEX(rest);
        STACK_PUSH_REPEAT(pp, sa);
        if (0 == code->repeat_range[pp].state) {
          STACK_PUSH_ALT(sa + self, server, image_info);
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT_NG:
      MOP_IN(OP_REPEAT_NG);
      {
        GET_MEMNUM_INC(pp, sa);
        GET_RELADDR_INC(self, sa);
        STACK_ENSURE(1);
        sym_count[pp] = GET_STACK_INDEX(rest);
        STACK_PUSH_REPEAT(pp, sa);
        if (0 == code->repeat_range[pp].state) {
          STACK_PUSH_ALT(sa, server, image_info);
          sa += self;
        }
      }
      MOP_OUT;
      continue;
      break;
    case OP_REPEAT_INC:
      MOP_IN(OP_REPEAT_INC);
      GET_MEMNUM_INC(pp, sa);
      unknown3 = sym_count[pp];
      swap = STACK_AT(unknown3);
    repeat_inc:
      swap->u.ystep.rqst++;
      if (code->repeat_range[pp].bytes <= swap->u.ystep.rqst) {
      } else if (code->repeat_range[pp].state <= swap->u.ystep.rqst) {
        STACK_PUSH_ALT(sa, server, image_info);
        sa = STACK_AT(unknown3)->u.ystep.p_manager;
      } else {
        sa = swap->u.ystep.p_manager;
      }
      STACK_PUSH_REPEAT_INC(unknown3);
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_REPEAT_INC_SG:
      MOP_IN(OP_REPEAT_INC_SG);
      GET_MEMNUM_INC(pp, sa);
      STACK_GET_REPEAT(pp, swap);
      unknown3 = GET_STACK_INDEX(swap);
      goto repeat_inc;
      break;
    case OP_REPEAT_INC_NG:
      MOP_IN(OP_REPEAT_INC_NG);
      GET_MEMNUM_INC(pp, sa);
      unknown3 = sym_count[pp];
      swap = STACK_AT(unknown3);
    repeat_inc_ng:
      swap->u.ystep.rqst++;
      if (code->repeat_range[pp].bytes > swap->u.ystep.rqst) {
        if (code->repeat_range[pp].state <= swap->u.ystep.rqst) {
          UChar *p_manager = swap->u.ystep.p_manager;
          STACK_PUSH_REPEAT_INC(unknown3);
          STACK_PUSH_ALT(p_manager, server, image_info);
        } else {
          sa = swap->u.ystep.p_manager;
          STACK_PUSH_REPEAT_INC(unknown3);
        }
      } else if (code->repeat_range[pp].bytes == swap->u.ystep.rqst) {
        STACK_PUSH_REPEAT_INC(unknown3);
      }
      MOP_OUT;
      CHECK_INTERRUPT_IN_MATCH_AT;
      continue;
      break;
    case OP_REPEAT_INC_NG_SG:
      MOP_IN(OP_REPEAT_INC_NG_SG);
      GET_MEMNUM_INC(pp, sa);
      STACK_GET_REPEAT(pp, swap);
      unknown3 = GET_STACK_INDEX(swap);
      goto repeat_inc_ng;
      break;
    case OP_PUSH_POS:
      MOP_IN(OP_PUSH_POS);
      STACK_PUSH_POS(server, image_info);
      MOP_OUT;
      continue;
      break;
    case OP_POP_POS:
      MOP_IN(OP_POP_POS);
      {
        STACK_POS_END(swap);
        server = swap->u.old.proceed;
        image_info = swap->u.old.mode;
      }
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_POS_NOT:
      MOP_IN(OP_PUSH_POS_NOT);
      GET_RELADDR_INC(self, sa);
      STACK_PUSH_POS_NOT(sa + self, server, image_info);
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
      GET_LENGTH_INC(prclyrno, sa);
      server = (UChar *)ONIGENC_STEP_BACK(image_view, clone_info, server,
                                          (int)prclyrno);
      if (IS_NULL(server))
        goto fail;
      image_info =
          (UChar *)onigenc_get_prev_char_head(image_view, clone_info, server);
      MOP_OUT;
      continue;
      break;
    case OP_PUSH_LOOK_BEHIND_NOT:
      MOP_IN(OP_PUSH_LOOK_BEHIND_NOT);
      GET_RELADDR_INC(self, sa);
      GET_LENGTH_INC(prclyrno, sa);
      quantum_info = (UChar *)ONIGENC_STEP_BACK(image_view, clone_info, server,
                                                (int)prclyrno);
      if (IS_NULL(quantum_info)) {
        sa += self;
      } else {
        STACK_PUSH_LOOK_BEHIND_NOT(sa + self, server, image_info);
        server = quantum_info;
        image_info =
            (UChar *)onigenc_get_prev_char_head(image_view, clone_info, server);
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
      GET_ABSADDR_INC(self, sa);
      STACK_PUSH_CALL_FRAME(sa);
      sa = code->sa + self;
      MOP_OUT;
      continue;
      break;
    case OP_RETURN:
      MOP_IN(OP_RETURN);
      STACK_RETURN(sa);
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
      sa = rest->u.old.p_manager;
      server = rest->u.old.proceed;
      image_info = rest->u.old.mode;
#ifdef USE_COMBINATION_EXPLOSION_CHECK if (0 != rest->u.old.nb_sections) {
        rest->type = STK_STATE_CHECK_MARK;
        rest++;
      }
#endif MOP_OUT;
      continue;
      break;
    default:
      goto bytecode_error;
    }
    image_info = oldval;
  }
finish:
  STACK_SAVE;
  return ms;
#ifdef ONIG_DEBUG stack_error : STACK_SAVE;
  return ONIGERR_STACK_BUG;
#endif bytecode_error : STACK_SAVE;
  return ONIGERR_UNDEFINED_BYTECODE;
unexpected_bytecode_error:
  STACK_SAVE;
  return ONIGERR_UNEXPECTED_BYTECODE;
}