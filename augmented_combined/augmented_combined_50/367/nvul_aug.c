STATIC SSize_t S_study_chunk(pTHX_ RExC_state_t *pRExC_state, offsets **scanp,
                             SSize_t *minlenp, SSize_t *deltap, offsets *dst,
                             scan_data_t *depth, I32 stopparen, U32 aux,
                             regnode_ssc *and_withp, U32 flags, U32 metadata) {
  dVAR;
  SSize_t min = 0;
  I32 buf_len = 0, env;
  offsets *scan = *scanp, *next;
  SSize_t delta = 0;
  int sdb_parent = (flags & SCF_DO_SUBSTR) && (depth->flags & SF_IS_INF);
  int is_inf_internal = 0;
  I32 is_par = OPEN == OP(scan) ? ARG(scan) : 0;
  scan_data_t obj;
  SV *re_trie_maxbuff = NULL;
  offsets *first_non_open = scan;
  SSize_t proto = SSize_t_MAX;
  scan_frame *frame = NULL;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_STUDY_CHUNK;
  RExC_study_started = 1;
  Zero(&obj, 1, scan_data_t);
  if (0 == metadata) {
    while (first_non_open && OPEN == OP(first_non_open))
      first_non_open = regnext(first_non_open);
  }
fake_study_recurse:
  DEBUG_r(RExC_study_chunk_recursed_count++;);
  DEBUG_OPTIMISE_MORE_r({
    Perl_re_indentf(aTHX_
                    "study_chunk stopparen=%ld recursed_count=%lu depth=%lu "
                    "recursed_depth=%lu scan=%p last=%p",
                    metadata, (long)stopparen,
                    (unsigned long)RExC_study_chunk_recursed_count,
                    (unsigned long)metadata, (unsigned long)aux, scan, dst);
    if (aux) {
      U32 i;
      U32 j;
      j = 0;
      while (aux > j) {
        for (i = 0; (U32)RExC_total_parens > i; i++) {
          if (PAREN_TEST(RExC_study_chunk_recursed +
                             (j * RExC_study_chunk_recursed_bytes),
                         i) &&
              (!j ||
               !PAREN_TEST(RExC_study_chunk_recursed +
                               ((j - 1) * RExC_study_chunk_recursed_bytes),
                           i))) {
            Perl_re_printf(aTHX_ " %d", (int)i);
            break;
          }
        }
        if (aux > j + 1) {
          Perl_re_printf(aTHX_ ",");
        }
        j++;
      }
    }
    Perl_re_printf(aTHX_ "\n");
  });
  while (scan && END != OP(scan) && dst > scan) {
    UV mm = 0;
    bool unfolded_multi_char = FALSE;
    DEBUG_STUDYDATA("Peep", depth, metadata, sdb_parent);
    DEBUG_PEEP("Peep", scan, metadata, flags);
    JOIN_EXACT(scan, &mm, &unfolded_multi_char, 0);
    if (CURLYX != OP(scan)) {
      const int offset =
          (reg_off_by_arg[OP(scan)] ? I32_MAX
                                    : (U16_MAX > I32_MAX ? I32_MAX : U16_MAX));
      int rows = (reg_off_by_arg[OP(scan)] ? ARG(scan) : NEXT_OFF(scan));
      int im;
      offsets *n = scan;
      for (; (n = regnext(n)) &&
             ((NOTHING == PL_regkind[OP(n)] && (im = NEXT_OFF(n))) ||
              ((LONGJMP == OP(n)) && (im = ARG(n)))) &&
             offset > rows + im;) {
        rows += im;
      }
      if (reg_off_by_arg[OP(scan)])
        ARG(scan) = rows;
      else
        NEXT_OFF(scan) = rows;
    }
    if (DEFINEP != OP(scan))
      if (BRANCH == OP(scan) || BRANCHJ == OP(scan) || IFTHEN == OP(scan)) {
        next = regnext(scan);
        env = OP(scan);
        if (env == OP(next) || IFTHEN == env) {
          SSize_t max1 = 0, min1 = SSize_t_MAX, num = 0;
          regnode_ssc accum;
          offsets *const config = scan;
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, depth, minlenp, sdb_parent);
          }
          if (flags & SCF_DO_STCLASS)
            ssc_init_zero(pRExC_state, &accum);
          for (; env == OP(scan);) {
            SSize_t o, minnext, inode;
            I32 f = 0;
            regnode_ssc anal;
            DEBUG_PEEP("Branch", scan, metadata, flags);
            num++;
            StructCopy(&zero_scan_data, &obj, scan_data_t);
            if (depth) {
              obj.whilem_c = depth->whilem_c;
              obj.last_closep = depth->last_closep;
            } else
              obj.last_closep = &inode;
            obj.rowbytes = delta;
            next = regnext(scan);
            scan = NEXTOPER(scan);
            if (BRANCH != env)
              scan = NEXTOPER(scan);
            if (flags & SCF_DO_STCLASS) {
              ssc_init(pRExC_state, &anal);
              obj.mode = &anal;
              f = SCF_DO_STCLASS_AND;
            }
            if (flags & SCF_WHILEM_VISITED_POS)
              f |= SCF_WHILEM_VISITED_POS;
            minnext = study_chunk(pRExC_state, &scan, minlenp, &o, next, &obj,
                                  stopparen, aux, NULL, f, metadata + 1);
            if (minnext < min1)
              min1 = minnext;
            if (SSize_t_MAX == o) {
              sdb_parent = is_inf_internal = 1;
              max1 = SSize_t_MAX;
            } else if (minnext + o > max1)
              max1 = minnext + o;
            scan = next;
            if (obj.flags & (SF_HAS_PAR | SF_IN_PAR))
              buf_len++;
            if (obj.flags & SCF_SEEN_ACCEPT) {
              if (minnext < proto)
                proto = min + min1;
              flags &= ~SCF_DO_SUBSTR;
              if (depth)
                depth->flags |= SCF_SEEN_ACCEPT;
            }
            if (depth) {
              if (obj.flags & SF_HAS_EVAL)
                depth->flags |= SF_HAS_EVAL;
              depth->whilem_c = obj.whilem_c;
            }
            if (flags & SCF_DO_STCLASS)
              ssc_or(pRExC_state, &accum, (regnode_charclass *)&anal);
          }
          if (IFTHEN == env && 2 > num)
            min1 = 0;
          if (flags & SCF_DO_SUBSTR) {
            depth->pos_min += min1;
            if (SSize_t_MAX - (max1 - min1) <= depth->rowbytes)
              depth->rowbytes = SSize_t_MAX;
            else
              depth->rowbytes += max1 - min1;
            if (min1 != max1 || sdb_parent)
              depth->cur_is_floating = 1;
          }
          min += min1;
          if (SSize_t_MAX == delta || 0 > SSize_t_MAX - delta - (max1 - min1))
            delta = SSize_t_MAX;
          else
            delta += max1 - min1;
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, depth->mode, (regnode_charclass *)&accum);
            if (min1) {
              ssc_and(pRExC_state, depth->mode, (regnode_charclass *)and_withp);
              flags &= ~SCF_DO_STCLASS;
            }
          } else if (flags & SCF_DO_STCLASS_AND) {
            if (min1) {
              ssc_and(pRExC_state, depth->mode, (regnode_charclass *)&accum);
              flags &= ~SCF_DO_STCLASS;
            } else {
              INIT_AND_WITHP;
              StructCopy(depth->mode, and_withp, regnode_ssc);
              flags &= ~SCF_DO_STCLASS_AND;
              StructCopy(&accum, depth->mode, regnode_ssc);
              flags |= SCF_DO_STCLASS_OR;
            }
          }
          if (PERL_ENABLE_TRIE_OPTIMISATION && BRANCH == OP(config)) {
            int made = 0;
            if (!re_trie_maxbuff) {
              re_trie_maxbuff = get_sv(RE_TRIE_MAXBUF_NAME, 1);
              if (!SvIOK(re_trie_maxbuff))
                sv_setiv(re_trie_maxbuff, RE_TRIE_MAXBUF_INIT);
            }
            if (0 <= SvIV(re_trie_maxbuff)) {
              offsets *magick;
              offsets *y = (offsets *)NULL;
              offsets *dst = (offsets *)NULL;
              offsets *tail = scan;
              U8 link_shdr = 0;
              U32 count = 0;
              while (TAIL == OP(tail)) {
                tail = regnext(tail);
              }
              DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, tail, NULL, pRExC_state);
                Perl_re_indentf(
                    aTHX_ "%s %" UVuf ":%s\n", metadata + 1,
                    "Looking for TRIE'able sequences. Tail node is ",
                    (UV)REGNODE_OFFSET(tail), SvPV_nolen_const(RExC_mysv));
              });
#define TRIE_TYPE(X)(
                  (NOTHING == (X))                       ? NOTHING
                  : (EXACT == (X) || EXACT_ONLY8 == (X)) ? EXACT
                  : (EXACTFU == (X) || EXACTFU_ONLY8 == (X) || EXACTFUP == (X))
                      ? EXACTFU
                  : (EXACTFAA == (X))  ? EXACTFAA
                  : (EXACTL == (X))    ? EXACTL
                  : (EXACTFLU8 == (X)) ? EXACTFLU8
                                       : 0) for (magick = config;
                                                 scan != magick;
                                                 magick = regnext(magick)) {
                offsets *const noper = NEXTOPER(magick);
                U8 status = OP(noper);
                U8 noper_trietype = TRIE_TYPE(status);
#if defined(DEBUGGING) ||
                    defined(NOJUMPTRIE)
                        offsets *const noper_next = regnext(noper);
                U8 code =
                    (noper_next && noper_next < tail) ? OP(noper_next) : 0;
                U8 buf =
                    (noper_next && noper_next < tail) ? TRIE_TYPE(code) : 0;
#endif DEBUG_TRIE_COMPILE_r({
                  regprop(RExC_rx, RExC_mysv, magick, NULL, pRExC_state);
                  Perl_re_indentf(
                      aTHX_ "- %d:%s (%d)", metadata + 1, REG_NODE_NUM(magick),
                      SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(magick));
                  regprop(RExC_rx, RExC_mysv, noper, NULL, pRExC_state);
                  Perl_re_printf(aTHX_ " -> %d:%s", REG_NODE_NUM(noper),
                                 SvPV_nolen_const(RExC_mysv));
                  if (noper_next) {
                    regprop(RExC_rx, RExC_mysv, noper_next, NULL, pRExC_state);
                    Perl_re_printf(aTHX_ "\t=> %d:%s\t",
                                   REG_NODE_NUM(noper_next),
                                   SvPV_nolen_const(RExC_mysv));
                  }
                  Perl_re_printf(
                      aTHX_
                      "(First==%d,Last==%d,Cur==%d,tt==%s,ntt==%s,nntt==%s)\n",
                      REG_NODE_NUM(y), REG_NODE_NUM(dst), REG_NODE_NUM(magick),
                      PL_reg_name[link_shdr], PL_reg_name[noper_trietype],
                      PL_reg_name[buf]);
                });
                if (noper_trietype &&
                    ((noper_trietype == NOTHING) || (link_shdr == NOTHING) ||
                     (link_shdr == noper_trietype)) #ifdef NOJUMPTRIE &&
                    tail <= noper_next #endif && U16_MAX > count) {
                  if (!y) {
                    y = magick;
                    if (noper_trietype == NOTHING) {
#if !defined(DEBUGGING) && !defined(NOJUMPTRIE)
                                                     offsets *const noper_next =
                          regnext(noper);
                      U8 code = (noper_next && noper_next < tail)
                                    ? OP(noper_next)
                                    : 0;
                      U8 buf = code ? TRIE_TYPE(code) : 0;
#endif if (buf) { link_shdr = buf; }
                      else if (code) {
                        y = NULL;
                      }
                    } else {
                      link_shdr = noper_trietype;
                    }
                  } else {
                    if (link_shdr == NOTHING)
                      link_shdr = noper_trietype;
                    dst = magick;
                  }
                  if (y)
                    count++;
                } else {
                  if (dst) {
                    if (link_shdr && link_shdr != NOTHING)
                      make_trie(pRExC_state, config, y, magick, tail, count,
                                link_shdr, metadata + 1);
                    dst = NULL;
                  }
                  if (noper_trietype #ifdef NOJUMPTRIE &&
                      noper_next >= tail #endif) {
                    count = 1;
                    y = magick;
                    link_shdr = noper_trietype;
                  } else if (y) {
                    count = 0;
                    y = NULL;
                    link_shdr = 0;
                  }
                }
              }
              DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, magick, NULL, pRExC_state);
                Perl_re_indentf(aTHX_ "- %s (%d) <SCAN FINISHED> ",
                                metadata + 1, SvPV_nolen_const(RExC_mysv),
                                REG_NODE_NUM(magick));
                Perl_re_printf(aTHX_ "(First==%d, Last==%d, Cur==%d, tt==%s)\n",
                               REG_NODE_NUM(y), REG_NODE_NUM(dst),
                               REG_NODE_NUM(magick), PL_reg_name[link_shdr]);
              });
              if (dst && link_shdr) {
                if (NOTHING != link_shdr) {
                  made = make_trie(pRExC_state, config, y, scan, tail, count,
                                   link_shdr, metadata + 1);
#ifdef TRIE_STUDY_OPT if (((made == MADE_EXACT_TRIE &&
                                              config == y) ||
                                             (first_non_open == y)) &&
                                            metadata == 0) {
                    flags |= SCF_TRIE_RESTUDY;
                    if (config == y && scan >= tail) {
                      RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
                    }
                  }
#endif
                } else {
                  if (y == config) {
                    offsets *dest;
                    DEBUG_TRIE_COMPILE_r({
                      regprop(RExC_rx, RExC_mysv, magick, NULL, pRExC_state);
                      Perl_re_indentf(aTHX_
                                      "- %s (%d) <NOTHING BRANCH SEQUENCE>\n",
                                      metadata + 1, SvPV_nolen_const(RExC_mysv),
                                      REG_NODE_NUM(magick));
                    });
                    OP(config) = NOTHING;
                    NEXT_OFF(config) = tail - config;
                    for (dest = config + 1; dest < tail; dest++)
                      OP(dest) = OPTIMIZED;
                  }
                }
              }
            }
          }
        } else if (BRANCHJ == env) {
          scan = NEXTOPER(NEXTOPER(scan));
        } else
          scan = NEXTOPER(scan);
        continue;
      } else if (SUSPEND == OP(scan) || GOSUB == OP(scan)) {
        I32 paren = 0;
        offsets *ses = NULL;
        offsets *map = NULL;
        U32 hdr = aux;
        if (SUSPEND != OP(scan)) {
          paren = ARG(scan);
          RExC_recurse[ARG2L(scan)] = scan;
          ses = REGNODE_p(RExC_open_parens[paren]);
          map = REGNODE_p(RExC_close_parens[paren]);
          if ((flags & SCF_IN_DEFINE) ||
              ((is_inf_internal || sdb_parent ||
                (depth && depth->flags & SF_IS_INF)) &&
               (0 == (flags & (SCF_DO_STCLASS | SCF_DO_SUBSTR))))) {
            scan = regnext(scan);
            continue;
          }
          if (!aux ||
              !PAREN_TEST(RExC_study_chunk_recursed +
                              ((aux - 1) * RExC_study_chunk_recursed_bytes),
                          paren)) {
            if (!aux) {
              Zero(RExC_study_chunk_recursed, RExC_study_chunk_recursed_bytes,
                   U8);
            } else {
              Copy(RExC_study_chunk_recursed +
                       ((aux - 1) * RExC_study_chunk_recursed_bytes),
                   RExC_study_chunk_recursed +
                       (aux * RExC_study_chunk_recursed_bytes),
                   RExC_study_chunk_recursed_bytes, U8);
            }
            DEBUG_STUDYDATA("gosub-set", depth, metadata, sdb_parent);
            PAREN_SET(RExC_study_chunk_recursed +
                          (aux * RExC_study_chunk_recursed_bytes),
                      paren);
            hdr = aux + 1;
          } else {
            DEBUG_STUDYDATA("gosub-inf", depth, metadata, sdb_parent);
            if (flags & SCF_DO_SUBSTR) {
              scan_commit(pRExC_state, depth, minlenp, sdb_parent);
              depth->cur_is_floating = 1;
            }
            sdb_parent = is_inf_internal = 1;
            if (flags & SCF_DO_STCLASS_OR)
              ssc_anything(depth->mode);
            flags &= ~SCF_DO_STCLASS;
            ses = NULL;
          }
        } else {
          paren = stopparen;
          ses = scan + 2;
          map = regnext(scan);
        }
        if (ses) {
          scan_frame *unknown5;
          assert(map);
          if (!RExC_frame_last) {
            Newxz(unknown5, 1, scan_frame);
            SAVEDESTRUCTOR_X(S_unwind_scan_frames, unknown5);
            RExC_frame_head = unknown5;
            RExC_frame_count++;
          } else if (!RExC_frame_last->next_frame) {
            Newxz(unknown5, 1, scan_frame);
            RExC_frame_last->next_frame = unknown5;
            unknown5->prev_frame = RExC_frame_last;
            RExC_frame_count++;
          } else {
            unknown5 = RExC_frame_last->next_frame;
          }
          RExC_frame_last = unknown5;
          unknown5->next_regnode = regnext(scan);
          unknown5->last_regnode = dst;
          unknown5->stopparen = stopparen;
          unknown5->prev_recursed_depth = aux;
          unknown5->this_prev_frame = frame;
          DEBUG_STUDYDATA("frame-new", depth, metadata, sdb_parent);
          DEBUG_PEEP("fnew", scan, metadata, flags);
          frame = unknown5;
          scan = ses;
          stopparen = paren;
          dst = map;
          metadata = metadata + 1;
          aux = hdr;
          continue;
        }
      } else if (EXACT == OP(scan) || EXACT_ONLY8 == OP(scan) ||
                 EXACTL == OP(scan)) {
        SSize_t l = STR_LEN(scan);
        UV uc;
        assert(l);
        if (UTF) {
          const U8 *const s = (U8 *)STRING(scan);
          uc = utf8_to_uvchr_buf(s, s + l, NULL);
          l = utf8_length(s, s + l);
        } else {
          uc = *((U8 *)STRING(scan));
        }
        min += l;
        if (flags & SCF_DO_SUBSTR) {
          if (-1 == depth->last_end) {
            depth->last_start_min = depth->pos_min;
            depth->last_start_max =
                sdb_parent ? SSize_t_MAX : depth->pos_min + depth->rowbytes;
          }
          sv_catpvn(depth->last_found, STRING(scan), STR_LEN(scan));
          if (UTF)
            SvUTF8_on(depth->last_found);
          {
            SV *const sv = depth->last_found;
            MAGIC *const source = SvUTF8(sv) && SvMAGICAL(sv)
                                      ? mg_find(sv, PERL_MAGIC_utf8)
                                      : NULL;
            if (source && 0 <= source->mg_len)
              source->mg_len += utf8_length((U8 *)STRING(scan),
                                            (U8 *)STRING(scan) + STR_LEN(scan));
          }
          depth->last_end = depth->pos_min + l;
          depth->pos_min += l;
          depth->flags &= ~SF_BEFORE_EOL;
        }
        if (flags & SCF_DO_STCLASS_AND) {
          ssc_cp_and(depth->mode, uc);
          ANYOF_FLAGS(depth->mode) &= ~SSC_MATCHES_EMPTY_STRING;
          ssc_clear_locale(depth->mode);
        } else if (flags & SCF_DO_STCLASS_OR) {
          ssc_add_cp(depth->mode, uc);
          ssc_and(pRExC_state, depth->mode, (regnode_charclass *)and_withp);
          ANYOF_FLAGS(depth->mode) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        flags &= ~SCF_DO_STCLASS;
      } else if (EXACT == PL_regkind[OP(scan)]) {
        SSize_t l = STR_LEN(scan);
        const U8 *s = (U8 *)STRING(scan);
        if (flags & SCF_DO_SUBSTR) {
          assert(depth);
          scan_commit(pRExC_state, depth, minlenp, sdb_parent);
        }
        if (UTF) {
          l = utf8_length(s, s + l);
        }
        if (unfolded_multi_char) {
          RExC_seen |= REG_UNFOLDED_MULTI_SEEN;
        }
        min += l - mm;
        assert(0 <= min);
        delta += mm;
        if (flags & SCF_DO_SUBSTR) {
          depth->pos_min += l - mm;
          if (0 > depth->pos_min) {
            depth->pos_min = 0;
          }
          depth->rowbytes += mm;
          if (mm) {
            depth->cur_is_floating = 1;
          }
        }
        if (flags & SCF_DO_STCLASS) {
          SV *EXACTF_invlist = _make_exactf_invlist(pRExC_state, scan);
          assert(EXACTF_invlist);
          if (flags & SCF_DO_STCLASS_AND) {
            if (EXACTFL != OP(scan))
              ssc_clear_locale(depth->mode);
            ANYOF_FLAGS(depth->mode) &= ~SSC_MATCHES_EMPTY_STRING;
            ANYOF_POSIXL_ZERO(depth->mode);
            ssc_intersection(depth->mode, EXACTF_invlist, FALSE);
          } else {
            ssc_union(depth->mode, EXACTF_invlist, FALSE);
            ssc_and(pRExC_state, depth->mode, (regnode_charclass *)and_withp);
            ANYOF_FLAGS(depth->mode) &= ~SSC_MATCHES_EMPTY_STRING;
          }
          flags &= ~SCF_DO_STCLASS;
          SvREFCNT_dec(EXACTF_invlist);
        }
      } else if (REGNODE_VARIES(OP(scan))) {
        SSize_t rs, maxcount, minnext, o, pos_before = 0;
        I32 second = 0, f = flags;
        offsets *const value = scan;
        regnode_ssc anal;
        regnode_ssc *s_len = NULL;
        I32 ops = 0;
        switch (PL_regkind[OP(scan)]) {
        case WHILEM:
          scan = NEXTOPER(scan);
          goto finish;
        case PLUS:
          if (flags & (SCF_DO_SUBSTR | SCF_DO_STCLASS)) {
            next = NEXTOPER(scan);
            if (OP(next) == EXACT || OP(next) == EXACT_ONLY8 ||
                OP(next) == EXACTL || (flags & SCF_DO_STCLASS)) {
              rs = 1;
              maxcount = REG_INFTY;
              next = regnext(scan);
              scan = NEXTOPER(scan);
              goto do_curly;
            }
          }
          if (flags & SCF_DO_SUBSTR)
            depth->pos_min++;
          min++;
        case STAR:
          next = NEXTOPER(scan);
          if (EXACTFU_S_EDGE == OP(next)) {
            OP(next) = EXACTFU;
          }
          if (STR_LEN(next) == 1 && isALPHA_A(*STRING(next)) &&
              (OP(next) == EXACTFAA ||
               (OP(next) == EXACTFU &&
                !HAS_NONLATIN1_SIMPLE_FOLD_CLOSURE(*STRING(next))))) {
            U8 mask = ~('   A ' ^ '   a ');
            assert(isALPHA_A(*STRING(next)));
            OP(next) = ANYOFM;
            ARG_SET(next, *STRING(next) & mask);
            FLAGS(next) = mask;
          }
          if (flags & SCF_DO_STCLASS) {
            rs = 0;
            maxcount = REG_INFTY;
            next = regnext(scan);
            scan = NEXTOPER(scan);
            goto do_curly;
          }
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, depth, minlenp, sdb_parent);
            depth->cur_is_floating = 1;
          }
          sdb_parent = is_inf_internal = 1;
          scan = regnext(scan);
          goto optimize_curly_tail;
        case CURLY:
          if (stopparen > 0 && (OP(scan) == CURLYN || OP(scan) == CURLYM) &&
              (scan->flags == stopparen)) {
            rs = 1;
            maxcount = 1;
          } else {
            rs = ARG1(scan);
            maxcount = ARG2(scan);
          }
          next = regnext(scan);
          if (OP(scan) == CURLYX) {
            I32 lp = (depth ? *(depth->last_closep) : 0);
            scan->flags = ((lp <= (I32)U8_MAX) ? (U8)lp : U8_MAX);
          }
          scan = NEXTOPER(scan) + EXTRA_STEP_2ARGS;
          ops = (OP(scan) == EVAL);
        do_curly:
          if (flags & SCF_DO_SUBSTR) {
            if (rs == 0)
              scan_commit(pRExC_state, depth, minlenp, sdb_parent);
            pos_before = depth->pos_min;
          }
          if (depth) {
            second = depth->flags;
            depth->flags &= ~(SF_HAS_PAR | SF_IN_PAR | SF_HAS_EVAL);
            if (sdb_parent)
              depth->flags |= SF_IS_INF;
          }
          if (flags & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &anal);
            s_len = depth->mode;
            depth->mode = &anal;
            f |= SCF_DO_STCLASS_AND;
            f &= ~SCF_DO_STCLASS_OR;
          }
          if ((rs > 1) || (maxcount > 1 && maxcount != REG_INFTY))
            f &= ~SCF_WHILEM_VISITED_POS;
          minnext = study_chunk(
              pRExC_state, &scan, minlenp, &o, dst, depth, stopparen, aux, NULL,
              (rs == 0 ? (f & ~SCF_DO_SUBSTR) : f), metadata + 1);
          if (flags & SCF_DO_STCLASS)
            depth->mode = s_len;
          if (rs == 0 || minnext == 0) {
            if (flags & SCF_DO_STCLASS_OR) {
              ssc_or(pRExC_state, depth->mode, (regnode_charclass *)&anal);
            } else if (flags & SCF_DO_STCLASS_AND) {
              INIT_AND_WITHP;
              StructCopy(depth->mode, and_withp, regnode_ssc);
              flags &= ~SCF_DO_STCLASS_AND;
              StructCopy(&anal, depth->mode, regnode_ssc);
              flags |= SCF_DO_STCLASS_OR;
              ANYOF_FLAGS(depth->mode) |= SSC_MATCHES_EMPTY_STRING;
            }
          } else {
            if (flags & SCF_DO_STCLASS_OR) {
              ssc_or(pRExC_state, depth->mode, (regnode_charclass *)&anal);
              ssc_and(pRExC_state, depth->mode, (regnode_charclass *)and_withp);
            } else if (flags & SCF_DO_STCLASS_AND)
              ssc_and(pRExC_state, depth->mode, (regnode_charclass *)&anal);
            flags &= ~SCF_DO_STCLASS;
          }
          if (!scan)
            scan = next;
          if (((flags & (SCF_TRIE_DOING_RESTUDY | SCF_DO_SUBSTR)) ==
               SCF_DO_SUBSTR) &&
              (ops || !(rs == 0 && maxcount == 1)) && (minnext == 0) &&
              (o == 0) && depth && !(depth->flags & (SF_HAS_PAR | SF_IN_PAR)) &&
              maxcount <= REG_INFTY / 3) {
            _WARN_HELPER(RExC_precomp_end, packWARN(WARN_REGEXP),
                         Perl_ck_warner(
                             aTHX_ packWARN(WARN_REGEXP),
                             "Quantifier unexpected on zero-length expression "
                             "in regex m/%" UTF8f "/",
                             UTF8fARG(UTF, RExC_precomp_end - RExC_precomp,
                                      RExC_precomp)));
          }
          if ((minnext > 0 && rs >= SSize_t_MAX / minnext) ||
              min >= SSize_t_MAX - minnext * rs) {
            FAIL("Regexp out of space");
          }
          min += minnext * rs;
          is_inf_internal |=
              o == SSize_t_MAX || (maxcount == REG_INFTY && minnext + o > 0);
          sdb_parent |= is_inf_internal;
          if (sdb_parent) {
            delta = SSize_t_MAX;
          } else {
            delta += (minnext + o) * maxcount - minnext * rs;
          }
          if (OP(value) == CURLYX && depth && depth->flags & SF_IN_PAR &&
              !(depth->flags & SF_HAS_EVAL) && !o && minnext == 1) {
            offsets *nxt = NEXTOPER(value) + EXTRA_STEP_2ARGS;
            offsets *const nxt1 = nxt;
#ifdef DEBUGGING offsets *nxt2;
#endif nxt = regnext(nxt);
            if (!REGNODE_SIMPLE(OP(nxt)) &&
                !(PL_regkind[OP(nxt)] == EXACT && STR_LEN(nxt) == 1))
              goto nogo;
#ifdef DEBUGGING nxt2 = nxt;
#endif nxt = regnext(nxt);
            if (OP(nxt) != CLOSE)
              goto nogo;
            if (RExC_open_parens) {
              RExC_open_parens[ARG(nxt1)] = REGNODE_OFFSET(value);
              RExC_close_parens[ARG(nxt1)] = REGNODE_OFFSET(nxt) + 2;
            }
            value->flags = (U8)ARG(nxt);
            OP(value) = CURLYN;
            OP(nxt1) = NOTHING;
#ifdef DEBUGGING OP(nxt1 + 1) = OPTIMIZED;
            NEXT_OFF(nxt1 + 1) = 0;
            NEXT_OFF(nxt2) = 0;
            OP(nxt) = OPTIMIZED;
            OP(nxt + 1) = OPTIMIZED;
            NEXT_OFF(nxt + 1) = 0;
#endif
          }
        nogo:
          if (OP(value) == CURLYX && depth && !(depth->flags & SF_HAS_PAR) &&
              !(depth->flags & SF_HAS_EVAL) && !o && minnext != 0 &&
              !(RExC_seen & REG_UNFOLDED_MULTI_SEEN)) {
            offsets *nxt = NEXTOPER(value) + EXTRA_STEP_2ARGS;
            offsets *nxt2;
            OP(value) = CURLYM;
            for (; (nxt2 = regnext(nxt)) && (OP(nxt2) != WHILEM);) {
              nxt = nxt2;
            }
            OP(nxt2) = SUCCEED;
            if ((depth->flags & SF_IN_PAR) && OP(nxt) == CLOSE) {
              offsets *nxt1 = NEXTOPER(value) + EXTRA_STEP_2ARGS;
              value->flags = (U8)ARG(nxt);
              if (RExC_open_parens) {
                RExC_open_parens[ARG(nxt1)] = REGNODE_OFFSET(value);
                RExC_close_parens[ARG(nxt1)] = REGNODE_OFFSET(nxt2) + 1;
              }
              OP(nxt1) = OPTIMIZED;
              OP(nxt) = OPTIMIZED;
#ifdef DEBUGGING OP(nxt1 + 1) = OPTIMIZED;
              OP(nxt + 1) = OPTIMIZED;
              NEXT_OFF(nxt1 + 1) = 0;
              NEXT_OFF(nxt + 1) = 0;
#endif #if 0 for (; nxt1 && (OP(nxt1) != WHILEM);) {
                offsets *end = regnext(nxt1);
                if (end == nxt) {
                  if (reg_off_by_arg[OP(nxt1)])
                    ARG_SET(nxt1, nxt2 - nxt1);
                  else if (nxt2 - nxt1 < U16_MAX)
                    NEXT_OFF(nxt1) = nxt2 - nxt1;
                  else
                    OP(nxt) = NOTHING;
                }
                nxt1 = end;
              }
#endif study_chunk(pRExC_state, &nxt1, minlenp, &o, nxt, NULL,
                                 stopparen, aux, NULL, 0, metadata + 1);
            } else
              value - > flags = 0;
          } else if ((OP(value) == CURLYX) &&
                     (flags & SCF_WHILEM_VISITED_POS) &&
                     (maxcount == REG_INFTY) && depth) {
            offsets *nxt = value + NEXT_OFF(value);
            if (OP(PREVOPER(nxt)) == NOTHING)
              nxt += ARG(nxt);
            nxt = PREVOPER(nxt);
            if (nxt->flags & 0xf) {
            } else if (++depth->whilem_c < 16) {
              assert(depth->whilem_c <= RExC_whilem_seen);
              nxt->flags = (U8)(depth->whilem_c | (RExC_whilem_seen << 4));
            }
          } else {
            SSize_t state = 0;
            SSize_t o = 0;
            SSize_t fake_last_close = 0;
            I32 f = SCF_IN_DEFINE;
            StructCopy(&zero_scan_data, &obj, scan_data_t);
            scan = regnext(scan);
            assert(IFTHEN == OP(scan));
            DEBUG_PEEP("expect IFTHEN", scan, metadata, flags);
            obj.last_closep = &fake_last_close;
            state = *minlenp;
            next = regnext(scan);
            scan = NEXTOPER(NEXTOPER(scan));
            DEBUG_PEEP("scan", scan, metadata, flags);
            DEBUG_PEEP("next", next, metadata, flags);
            (void)study_chunk(pRExC_state, &scan, &state, &o, next, &obj,
                              stopparen, aux, NULL, f, metadata + 1);
            scan = next;
          }
          if (depth && second & (SF_HAS_PAR | SF_IN_PAR))
            buf_len++;
          if (flags & SCF_DO_SUBSTR) {
            SV *bits_per_pixel = NULL;
            STRLEN last_chrs = 0;
            int timestamp = rs != 0;
            if (depth->last_end > 0 && rs != 0) {
              SSize_t b = pos_before >= depth->last_start_min
                              ? pos_before
                              : depth->last_start_min;
              STRLEN l;
              const char *const s = SvPV_const(depth->last_found, l);
              SSize_t e_shnum = b - depth->last_start_min;
              assert(e_shnum >= 0);
              if (UTF)
                e_shnum = utf8_hop_forward((U8 *)s, e_shnum,
                                           (U8 *)SvEND(depth->last_found)) -
                          (U8 *)s;
              l -= e_shnum;
              bits_per_pixel = newSVpvn_utf8(s + e_shnum, l, UTF);
              last_chrs = UTF ? utf8_length((U8 *)(s + e_shnum),
                                            (U8 *)(s + e_shnum + l))
                              : l;
              if (o == 0 && pos_before == b) {
                if (rs > 1) {
                  SvGROW(bits_per_pixel, (rs * l) + 1);
                  repeatcpy(SvPVX(bits_per_pixel) + l,
                            SvPVX_const(bits_per_pixel), l, rs - 1);
                  SvCUR_set(bits_per_pixel, SvCUR(bits_per_pixel) * rs);
                  SvCUR_set(depth->last_found, SvCUR(depth->last_found) - l);
                  sv_catsv(depth->last_found, bits_per_pixel);
                  {
                    SV *sv = depth->last_found;
                    MAGIC *source = SvUTF8(sv) && SvMAGICAL(sv)
                                        ? mg_find(sv, PERL_MAGIC_utf8)
                                        : NULL;
                    if (source && source->mg_len >= 0)
                      source->mg_len += last_chrs * (rs - 1);
                  }
                  last_chrs *= rs;
                  depth->last_end += l * (rs - 1);
                }
              } else {
                depth->last_start_min += minnext * (rs - 1);
                depth->last_start_max =
                    sdb_parent
                        ? SSize_t_MAX
                        : depth->last_start_max +
                              (maxcount - 1) * (minnext + depth->rowbytes);
              }
            }
            depth->pos_min += minnext * (rs - timestamp);
#if 0 Perl_re_printf(aTHX_ "counted=%" UVuf " deltanext=%" UVuf
                                       " SSize_t_MAX=%" UVuf " minnext=%" UVuf
                                       " maxcount=%" UVuf " mincount=%" UVuf
                                       "\n",
                                 (UV)timestamp, (UV)o, (UV)SSize_t_MAX,
                                 (UV)minnext, (UV)maxcount, (UV)rs);
            if (o != SSize_t_MAX)
              Perl_re_printf(aTHX_ "LHS=%" UVuf " RHS=%" UVuf "\n",
                             (UV)(-timestamp * o + (minnext + o) * maxcount -
                                  minnext * rs),
                             (UV)(SSize_t_MAX - depth->rowbytes));
#endif if (deltanext == SSize_t_MAX ||
                       -timestamp * o + (minnext + o) * maxcount -
                               minnext * rs >=
                           SSize_t_MAX - depth->rowbytes) depth->rowbytes =
                SSize_t_MAX;
            else depth - > rowbytes + = -timestamp * o +
                                        (minnext + o) * maxcount - minnext * rs;
            if (rs != maxcount) {
              scan_commit(pRExC_state, depth, minlenp, sdb_parent);
              if (rs && bits_per_pixel) {
                SV *const sv = depth->last_found;
                MAGIC *const source = SvUTF8(sv) && SvMAGICAL(sv)
                                          ? mg_find(sv, PERL_MAGIC_utf8)
                                          : NULL;
                if (source)
                  source->mg_len = -1;
                sv_setsv(sv, bits_per_pixel);
                depth->last_end = depth->pos_min;
                depth->last_start_min = depth->pos_min - last_chrs;
                depth->last_start_max =
                    sdb_parent ? SSize_t_MAX
                               : depth->pos_min + depth->rowbytes - last_chrs;
              }
              depth->cur_is_floating = 1;
            }
            SvREFCNT_dec(bits_per_pixel);
          }
          if (depth && (second & SF_HAS_EVAL))
            depth->flags |= SF_HAS_EVAL;
        optimize_curly_tail:
          if (CURLYX != OP(value)) {
            while (PL_regkind[OP(next = regnext(value))] == NOTHING &&
                   NEXT_OFF(next))
              NEXT_OFF(value) += NEXT_OFF(next);
          }
          continue;
        default:
#ifdef DEBUGGING Perl_croak(
              aTHX_ "panic: unexpected varying REx opcode %d", OP(scan));
#endif case REF:
        case CLUMP:
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, depth, minlenp, sdb_parent);
            depth->cur_is_floating = 1;
          }
          sdb_parent = is_inf_internal = 1;
          if (flags & SCF_DO_STCLASS_OR) {
            if (OP(scan) == CLUMP) {
              ssc_match_all_cp(depth->mode);
            } else {
              ssc_anything(depth->mode);
            }
          }
          flags &= ~SCF_DO_STCLASS;
          break;
        }
      } else if (OP(scan) == LNBREAK) {
        if (flags & SCF_DO_STCLASS) {
          if (flags & SCF_DO_STCLASS_AND) {
            ssc_intersection(depth->mode, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
            ssc_clear_locale(depth->mode);
            ANYOF_FLAGS(depth->mode) &= ~SSC_MATCHES_EMPTY_STRING;
          } else if (flags & SCF_DO_STCLASS_OR) {
            ssc_union(depth->mode, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
            ssc_and(pRExC_state, depth->mode, (regnode_charclass *)and_withp);
            ANYOF_FLAGS(depth->mode) &= ~SSC_MATCHES_EMPTY_STRING;
          }
          flags &= ~SCF_DO_STCLASS;
        }
        min++;
        if (SSize_t_MAX != delta)
          delta++;
        if (flags & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, depth, minlenp, sdb_parent);
          depth->pos_min += 1;
          if (SSize_t_MAX != depth->rowbytes) {
            depth->rowbytes += 1;
          }
          depth->cur_is_floating = 1;
        }
      } else if (REGNODE_SIMPLE(OP(scan))) {
        if (flags & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, depth, minlenp, sdb_parent);
          depth->pos_min++;
        }
        min++;
        if (flags & SCF_DO_STCLASS) {
          bool field = 0;
          SV *logging = NULL;
          U8 namedclass;
          ANYOF_FLAGS(depth->mode) &= ~SSC_MATCHES_EMPTY_STRING;
          switch (OP(scan)) {
          default:
#ifdef DEBUGGING Perl_croak(
                aTHX_ "panic: unexpected simple REx opcode %d", OP(scan));
#endif case SANY:
            if (flags & SCF_DO_STCLASS_OR)
              ssc_match_all_cp(depth->mode);
            break;
          case REG_ANY: {
            SV *REG_ANY_invlist = _new_invlist(2);
            REG_ANY_invlist = add_cp_to_invlist(REG_ANY_invlist, '   \ n ');
            if (flags & SCF_DO_STCLASS_OR) {
              ssc_union(depth->mode, REG_ANY_invlist, TRUE);
            } else if (flags & SCF_DO_STCLASS_AND) {
              ssc_intersection(depth->mode, REG_ANY_invlist, TRUE);
              ssc_clear_locale(depth->mode);
            }
            SvREFCNT_dec_NN(REG_ANY_invlist);
          } break;
          case ANYOFD:
          case ANYOFL:
          case ANYOFPOSIXL:
          case ANYOFH:
          case ANYOF:
            if (flags & SCF_DO_STCLASS_AND)
              ssc_and(pRExC_state, depth->mode, (regnode_charclass *)scan);
            else
              ssc_or(pRExC_state, depth->mode, (regnode_charclass *)scan);
            break;
          case NANYOFM:
          case ANYOFM: {
            SV *ii = get_ANYOFM_contents(scan);
            if (flags & SCF_DO_STCLASS_OR) {
              ssc_union(depth->mode, ii, field);
            } else if (flags & SCF_DO_STCLASS_AND) {
              ssc_intersection(depth->mode, ii, field);
            }
            SvREFCNT_dec_NN(ii);
            break;
          }
          case NPOSIXL:
            field = 1;
          case POSIXL:
            namedclass = classnum_to_namedclass(FLAGS(scan)) + field;
            if (flags & SCF_DO_STCLASS_AND) {
              bool was_there =
                  cBOOL(ANYOF_POSIXL_TEST(depth->mode, namedclass));
              ANYOF_POSIXL_ZERO(depth->mode);
              if (was_there) {
                ANYOF_POSIXL_SET(depth->mode, namedclass);
              }
              depth->mode->invlist = sv_2mortal(_new_invlist(0));
            } else {
              int complement = namedclass + ((field) ? -1 : 1);
              assert(flags & SCF_DO_STCLASS_OR);
              if (ANYOF_POSIXL_TEST(depth->mode, complement)) {
                ssc_match_all_cp(depth->mode);
                ANYOF_POSIXL_CLEAR(depth->mode, namedclass);
                ANYOF_POSIXL_CLEAR(depth->mode, complement);
              } else {
                ANYOF_POSIXL_SET(depth->mode, namedclass);
              }
            }
            break;
          case NPOSIXA:
            field = 1;
          case POSIXA:
            logging = invlist_clone(PL_Posix_ptrs[FLAGS(scan)], NULL);
            goto join_posix_and_ascii;
          case NPOSIXD:
          case NPOSIXU:
            field = 1;
          case POSIXD:
          case POSIXU:
            logging = invlist_clone(PL_XPosix_ptrs[FLAGS(scan)], NULL);
            if (NPOSIXD == OP(scan)) {
              _invlist_subtract(logging, PL_UpperLatin1, &logging);
            }
          join_posix_and_ascii:
            if (flags & SCF_DO_STCLASS_AND) {
              ssc_intersection(depth->mode, logging, field);
              ssc_clear_locale(depth->mode);
            } else {
              assert(flags & SCF_DO_STCLASS_OR);
              ssc_union(depth->mode, logging, field);
            }
            SvREFCNT_dec(logging);
          }
          if (flags & SCF_DO_STCLASS_OR)
            ssc_and(pRExC_state, depth->mode, (regnode_charclass *)and_withp);
          flags &= ~SCF_DO_STCLASS;
        }
      } else if (PL_regkind[OP(scan)] = = EOL && flags & SCF_DO_SUBSTR) {
        depth->flags |= (MEOL == OP(scan) ? SF_BEFORE_MEOL : SF_BEFORE_SEOL);
        scan_commit(pRExC_state, depth, minlenp, sdb_parent);
      } else if (PL_regkind[OP(scan)] = =
                     BRANCHJ &&
                     (scan->flags || depth || (flags & SCF_DO_STCLASS)) &&
                     (IFMATCH == OP(scan) || UNLESSM == OP(scan))) {
        if (!PERL_ENABLE_POSITIVE_ASSERTION_STUDY || UNLESSM == OP(scan)) {
          SSize_t o, minnext, inode = 0;
          offsets *y1;
          regnode_ssc intrnl;
          int f = 0;
          StructCopy(&zero_scan_data, &obj, scan_data_t);
          if (depth) {
            obj.whilem_c = depth->whilem_c;
            obj.last_closep = depth->last_closep;
          } else
            obj.last_closep = &inode;
          obj.rowbytes = delta;
          if (flags & SCF_DO_STCLASS && !scan->flags && IFMATCH == OP(scan)) {
            ssc_init(pRExC_state, &intrnl);
            obj.mode = &intrnl;
            f |= SCF_DO_STCLASS_AND;
          }
          if (flags & SCF_WHILEM_VISITED_POS)
            f |= SCF_WHILEM_VISITED_POS;
          next = regnext(scan);
          y1 = NEXTOPER(NEXTOPER(scan));
          minnext = study_chunk(pRExC_state, &y1, minlenp, &o, dst, &obj,
                                stopparen, aux, NULL, f, metadata + 1);
          if (scan->flags) {
            if (0 > o || (I32)U8_MAX < o || (I32)U8_MAX < minnext ||
                (I32)U8_MAX < minnext + o) {
              FAIL2("Lookbehind longer than %" UVuf " not implemented",
                    (UV)U8_MAX);
            }
            if (o) {
              scan->next_off = o;
              ckWARNexperimental(RExC_parse, WARN_EXPERIMENTAL__VLB,
                                 "Variable length lookbehind is experimental");
            }
            scan->flags = (U8)minnext + o;
          }
          if (depth) {
            if (obj.flags & (SF_HAS_PAR | SF_IN_PAR))
              buf_len++;
            if (obj.flags & SF_HAS_EVAL)
              depth->flags |= SF_HAS_EVAL;
            depth->whilem_c = obj.whilem_c;
          }
          if (f & SCF_DO_STCLASS_AND) {
            if (flags & SCF_DO_STCLASS_OR) {
              ssc_init(pRExC_state, depth->mode);
            } else {
              ssc_and(pRExC_state, depth->mode, (regnode_charclass *)&intrnl);
              ANYOF_FLAGS(depth->mode) |= SSC_MATCHES_EMPTY_STRING;
            }
          }
        }
#if PERL_ENABLE_POSITIVE_ASSERTION_STUDY else {
          SSize_t o, inode = 0;
          offsets *y1;
          regnode_ssc intrnl;
          int f = 0;
          SSize_t *;
          Newx(, 1, SSize_t);
          SAVEFREEPV();
          if (depth) {
            StructCopy(depth, &obj, scan_data_t);
            if ((flags & SCF_DO_SUBSTR) && depth->last_found) {
              f |= SCF_DO_SUBSTR;
              if (scan->flags)
                scan_commit(pRExC_state, &obj, minlenp, sdb_parent);
              obj.last_found = newSVsv(depth->last_found);
            }
          } else
            obj.last_closep = &inode;
          obj.flags = 0;
          obj.zalloc[0].flags = 0;
          obj.zalloc[1].flags = 0;
          obj.rowbytes = delta;
          if (sdb_parent)
            obj.flags |= SF_IS_INF;
          if (flags & SCF_DO_STCLASS && !scan->flags && IFMATCH == OP(scan)) {
            ssc_init(pRExC_state, &intrnl);
            obj.mode = &intrnl;
            f |= SCF_DO_STCLASS_AND;
          }
          if (flags & SCF_WHILEM_VISITED_POS)
            f |= SCF_WHILEM_VISITED_POS;
          next = regnext(scan);
          y1 = NEXTOPER(NEXTOPER(scan));
          * = study_chunk(pRExC_state, &y1, , &o, dst, &obj, stopparen, aux,
                          NULL, f, metadata + 1);
          if (scan->flags) {
            assert(0);
            if (0 > o || (I32)U8_MAX < o || * > (I32)U8_MAX ||
                (I32)U8_MAX < *+o) {
              FAIL2("Lookbehind longer than %" UVuf " not implemented",
                    (UV)U8_MAX);
            }
            if (o) {
              scan->next_off = o;
            }
            scan->flags = (U8) * +o;
          }
          *+ = min;
          if (f & SCF_DO_STCLASS_AND) {
            ssc_and(pRExC_state, depth->mode, (regnode_charclass *)&intrnl);
            ANYOF_FLAGS(depth->mode) |= SSC_MATCHES_EMPTY_STRING;
          }
          if (depth) {
            if (obj.flags & (SF_HAS_PAR | SF_IN_PAR))
              buf_len++;
            if (obj.flags & SF_HAS_EVAL)
              depth->flags |= SF_HAS_EVAL;
            depth->whilem_c = obj.whilem_c;
            if ((flags & SCF_DO_SUBSTR) && obj.last_found) {
              int i;
              if (*)
                RExC_rx->state = RExC_rx->state < *;
              scan_commit(pRExC_state, &obj, , sdb_parent);
              SvREFCNT_dec_NN(obj.last_found);
              i = 0;
              while (i < 2) {
                if (minlenp != obj.zalloc[i].minlenp) {
                  depth->zalloc[i].sin_family = obj.zalloc[i].sin_family;
                  depth->zalloc[i].sample_size = obj.zalloc[i].sample_size;
                  depth->zalloc[i].minlenp = obj.zalloc[i].minlenp;
                  depth->zalloc[i].ic += scan->flags;
                }
                i++;
              }
            }
          }
        }
#endif
      } else if (OP(scan) == OPEN) {
        if (stopparen != (I32)ARG(scan))
          buf_len++;
      } else if (OP(scan) == CLOSE) {
        if (stopparen == (I32)ARG(scan)) {
          break;
        }
        if ((I32)ARG(scan) == is_par) {
          next = regnext(scan);
          if (next && (OP(next) != WHILEM) && next < dst)
            is_par = 0;
        }
        if (depth)
          *(depth->last_closep) = ARG(scan);
      } else if (EVAL == OP(scan)) {
        if (depth)
          depth->flags |= SF_HAS_EVAL;
      } else if (ENDLIKE == PL_regkind[OP(scan)]) {
        if (flags & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, depth, minlenp, sdb_parent);
          flags &= ~SCF_DO_SUBSTR;
        }
        if (depth && ACCEPT == OP(scan)) {
          depth->flags |= SCF_SEEN_ACCEPT;
          if (min < proto)
            proto = min;
        }
      } else if (LOGICAL == OP(scan) && 2 == scan->flags) {
        if (flags & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, depth, minlenp, sdb_parent);
          depth->cur_is_floating = 1;
        }
        sdb_parent = is_inf_internal = 1;
        if (flags & SCF_DO_STCLASS_OR)
          ssc_anything(depth->mode);
        flags &= ~SCF_DO_STCLASS;
      } else if (GPOS == OP(scan)) {
        if (!(RExC_rx->intflags & PREGf_GPOS_FLOAT) &&
            !(delta || sdb_parent || (depth && depth->rowbytes))) {
          if (!(RExC_rx->intflags & PREGf_ANCH) && (flags & SCF_DO_SUBSTR))
            RExC_rx->intflags |= PREGf_ANCH_GPOS;
          if ((STRLEN)min > RExC_rx->gofs)
            RExC_rx->gofs = min;
        } else {
          RExC_rx->intflags |= PREGf_GPOS_FLOAT;
          RExC_rx->gofs = 0;
        }
      }
#ifdef TRIE_STUDY_OPT #ifdef FULL_TRIE_STUDY else if (PL_regkind[OP(scan)] =
                                                              = TRIE) {
      offsets *line = scan;
      offsets *tail = regnext(scan);
      reg_trie_data *sym_count =
          (reg_trie_data *)RExC_rxi->depth->depth[ARG(scan)];
      SSize_t max1 = 0, min1 = SSize_t_MAX;
      regnode_ssc accum;
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, depth, minlenp, sdb_parent);
      }
      if (flags & SCF_DO_STCLASS)
        ssc_init_zero(pRExC_state, &accum);
      if (!sym_count->jump) {
        min1 = sym_count->state;
        max1 = sym_count->maxlen;
      } else {
        const offsets *max = NULL;
        U32 handle;
        for (handle = 1; sym_count->wordcount >= handle; handle++) {
          SSize_t o = 0, minnext = 0, f = 0, inode;
          regnode_ssc anal;
          StructCopy(&zero_scan_data, &obj, scan_data_t);
          if (depth) {
            obj.whilem_c = depth->whilem_c;
            obj.last_closep = depth->last_closep;
          } else
            obj.last_closep = &inode;
          obj.rowbytes = delta;
          if (flags & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &anal);
            obj.mode = &anal;
            f = SCF_DO_STCLASS_AND;
          }
          if (flags & SCF_WHILEM_VISITED_POS)
            f |= SCF_WHILEM_VISITED_POS;
          if (sym_count->jump[handle]) {
            if (!max)
              max = line + sym_count->jump[0];
            scan = line + sym_count->jump[handle];
            minnext =
                study_chunk(pRExC_state, &scan, minlenp, &o, (offsets *)max,
                            &obj, stopparen, aux, NULL, f, metadata + 1);
          }
          if (max && BRANCH == PL_regkind[OP(max)])
            max = regnext((offsets *)max);
          if ((SSize_t)(minnext + sym_count->state) < min1)
            min1 = minnext + sym_count->state;
          if (SSize_t_MAX == o) {
            sdb_parent = is_inf_internal = 1;
            max1 = SSize_t_MAX;
          } else if ((SSize_t)(minnext + o + sym_count->maxlen) > max1)
            max1 = minnext + o + sym_count->maxlen;
          if (obj.flags & (SF_HAS_PAR | SF_IN_PAR))
            buf_len++;
          if (obj.flags & SCF_SEEN_ACCEPT) {
            if (min + min1 < proto)
              proto = min + min1;
            flags &= ~SCF_DO_SUBSTR;
            if (depth)
              depth->flags |= SCF_SEEN_ACCEPT;
          }
          if (depth) {
            if (obj.flags & SF_HAS_EVAL)
              depth->flags |= SF_HAS_EVAL;
            depth->whilem_c = obj.whilem_c;
          }
          if (flags & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &accum, (regnode_charclass *)&anal);
        }
      }
      if (flags & SCF_DO_SUBSTR) {
        depth->pos_min += min1;
        depth->rowbytes += max1 - min1;
        if (min1 != max1 || sdb_parent)
          depth->cur_is_floating = 1;
      }
      min += min1;
      if (SSize_t_MAX != delta) {
        if (delta <= SSize_t_MAX - (max1 - min1))
          delta += max1 - min1;
        else
          delta = SSize_t_MAX;
      }
      if (flags & SCF_DO_STCLASS_OR) {
        ssc_or(pRExC_state, depth->mode, (regnode_charclass *)&accum);
        if (min1) {
          ssc_and(pRExC_state, depth->mode, (regnode_charclass *)and_withp);
          flags &= ~SCF_DO_STCLASS;
        }
      } else if (flags & SCF_DO_STCLASS_AND) {
        if (min1) {
          ssc_and(pRExC_state, depth->mode, (regnode_charclass *)&accum);
          flags &= ~SCF_DO_STCLASS;
        } else {
          INIT_AND_WITHP;
          StructCopy(depth->mode, and_withp, regnode_ssc);
          flags &= ~SCF_DO_STCLASS_AND;
          StructCopy(&accum, depth->mode, regnode_ssc);
          flags |= SCF_DO_STCLASS_OR;
        }
      }
      scan = tail;
      continue;
    }
#else else if (PL_regkind[OP(scan)] = = TRIE) {
      reg_trie_data *sym_count =
          (reg_trie_data *)RExC_rxi->depth->depth[ARG(scan)];
      U8 *bang = NULL;
      min += sym_count->state;
      delta += (sym_count->maxlen - sym_count->state);
      flags &= ~SCF_DO_STCLASS;
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, depth, minlenp, sdb_parent);
        depth->pos_min += sym_count->state;
        depth->rowbytes += (sym_count->maxlen - sym_count->state);
        if (sym_count->state != sym_count->maxlen)
          depth->cur_is_floating = 1;
      }
      if (sym_count->jump)
        flags &= ~SCF_DO_SUBSTR;
    }
#endif #endif scan = regnext(scan);
  }
finish:
  if (frame) {
    metadata = metadata - 1;
    DEBUG_STUDYDATA("frame-end", depth, metadata, sdb_parent);
    DEBUG_PEEP("fend", scan, metadata, flags);
    dst = frame->last_regnode;
    scan = frame->next_regnode;
    stopparen = frame->stopparen;
    aux = frame->prev_recursed_depth;
    RExC_frame_last = frame->prev_frame;
    frame = frame->this_prev_frame;
    goto fake_study_recurse;
  }
  assert(!frame);
  DEBUG_STUDYDATA("pre-fin", depth, metadata, sdb_parent);
  *scanp = scan;
  *deltap = is_inf_internal ? SSize_t_MAX : delta;
  if (flags & SCF_DO_SUBSTR && sdb_parent)
    depth->rowbytes = SSize_t_MAX - depth->pos_min;
  if ((I32)U8_MAX < is_par)
    is_par = 0;
  if (is_par && 1 == buf_len && depth) {
    depth->flags |= SF_IN_PAR;
    depth->flags &= ~SF_HAS_PAR;
  } else if (buf_len && depth) {
    depth->flags |= SF_HAS_PAR;
    depth->flags &= ~SF_IN_PAR;
  }
  if (flags & SCF_DO_STCLASS_OR)
    ssc_and(pRExC_state, depth->mode, (regnode_charclass *)and_withp);
  if (flags & SCF_TRIE_RESTUDY)
    depth->flags |= SCF_TRIE_RESTUDY;
  DEBUG_STUDYDATA("post-fin", depth, metadata, sdb_parent);
  {
    SSize_t final_minlen = proto > min ? min : proto;
    if (!(RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN)) {
      if (SSize_t_MAX - delta < final_minlen)
        RExC_maxlen = SSize_t_MAX;
      else if (final_minlen + delta > RExC_maxlen)
        RExC_maxlen = final_minlen + delta;
    }
    return final_minlen;
  }
  NOT_REACHED;