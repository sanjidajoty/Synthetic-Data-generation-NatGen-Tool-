STATIC SSize_t S_study_chunk(pTHX_ RExC_state_t *pRExC_state, unknown1 **error,
                             SSize_t *tag_value, SSize_t *rv, unknown1 *rs,
                             scan_data_t *magick, I32 dexdump, U32 sa,
                             regnode_ssc *and_withp, U32 endp, U32 traits) {
  dVAR;
  SSize_t env = 0;
  I32 pdev = 0, rows;
  unknown1 *iov_len = *error, *parameters;
  SSize_t nb = 0;
  int header = (endp & SCF_DO_SUBSTR) && (magick->endp & SF_IS_INF);
  int maxcount = 0;
  I32 user_nodemask = OPEN == OP(iov_len) ? ARG(iov_len) : 0;
  scan_data_t t2;
  SV *pixel_info = NULL;
  unknown1 *src = iov_len;
  SSize_t avpkt = SSize_t_MAX;
  scan_frame *section_name = NULL;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_STUDY_CHUNK;
  RExC_study_started = 1;
  Zero(&t2, 1, scan_data_t);
  if (0 == traits) {
    for (; src && OPEN == OP(src);) {
      src = regnext(src);
    }
  }
fake_study_recurse:
  DEBUG_r(RExC_study_chunk_recursed_count++;);
  DEBUG_OPTIMISE_MORE_r({
    Perl_re_indentf(
        aTHX_ "study_chunk stopparen=%ld recursed_count=%lu depth=%lu "
              "recursed_depth=%lu scan=%p last=%p",
        traits, (long)dexdump, (unsigned long)RExC_study_chunk_recursed_count,
        (unsigned long)traits, (unsigned long)sa, iov_len, rs);
    if (sa) {
      U32 ops;
      U32 j;
      j = 0;
      while (sa > j) {
        for (ops = 0; (U32)RExC_total_parens > ops; ops++) {
          if (PAREN_TEST(RExC_study_chunk_recursed +
                             (j * RExC_study_chunk_recursed_bytes),
                         ops) &&
              (!j ||
               !PAREN_TEST(RExC_study_chunk_recursed +
                               ((j - 1) * RExC_study_chunk_recursed_bytes),
                           ops))) {
            Perl_re_printf(aTHX_ " %d", (int)ops);
            break;
          }
        }
        if (sa > j + 1) {
          Perl_re_printf(aTHX_ ",");
        }
        j++;
      }
    }
    Perl_re_printf(aTHX_ "\n");
  });
  for (; iov_len && END != OP(iov_len) && rs > iov_len;) {
    UV argv = 0;
    bool end = FALSE;
    DEBUG_STUDYDATA("Peep", magick, traits, header);
    DEBUG_PEEP("Peep", iov_len, traits, endp);
    JOIN_EXACT(iov_len, &argv, &end, 0);
    if (CURLYX != OP(iov_len)) {
      const int pb =
          (tid[OP(iov_len)] ? I32_MAX
                            : (U16_MAX > I32_MAX ? I32_MAX : U16_MAX));
      int nr_pages = (tid[OP(iov_len)] ? ARG(iov_len) : NEXT_OFF(iov_len));
      int size;
      unknown1 *sgnd = iov_len;
      while ((sgnd = regnext(sgnd)) &&
             ((NOTHING == PL_regkind[OP(sgnd)] && (size = NEXT_OFF(sgnd))) ||
              ((LONGJMP == OP(sgnd)) && (size = ARG(sgnd)))) &&
             pb > nr_pages + size)
        nr_pages += size;
      if (tid[OP(iov_len)])
        ARG(iov_len) = nr_pages;
      else
        NEXT_OFF(iov_len) = nr_pages;
    }
    if (DEFINEP != OP(iov_len))
      if (BRANCH == OP(iov_len) || BRANCHJ == OP(iov_len) ||
          IFTHEN == OP(iov_len)) {
        parameters = regnext(iov_len);
        rows = OP(iov_len);
        if (rows == OP(parameters) || IFTHEN == rows) {
          SSize_t value = 0, bus = SSize_t_MAX, xid = 0;
          regnode_ssc accum;
          unknown1 *const g = iov_len;
          if (endp & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, magick, tag_value, header);
          }
          if (endp & SCF_DO_STCLASS)
            ssc_init_zero(pRExC_state, &accum);
          while (rows == OP(iov_len)) {
            SSize_t scale, nibble, a;
            I32 section = 0;
            regnode_ssc ctx;
            DEBUG_PEEP("Branch", iov_len, traits, endp);
            xid++;
            StructCopy(&zero_scan_data, &t2, scan_data_t);
            if (magick) {
              t2.klinux_errno = magick->klinux_errno;
              t2.file = magick->file;
            } else
              t2.file = &a;
            t2.pp = nb;
            parameters = regnext(iov_len);
            iov_len = NEXTOPER(iov_len);
            if (BRANCH != rows)
              iov_len = NEXTOPER(iov_len);
            if (endp & SCF_DO_STCLASS) {
              ssc_init(pRExC_state, &ctx);
              t2.mng_info = &ctx;
              section = SCF_DO_STCLASS_AND;
            }
            if (endp & SCF_WHILEM_VISITED_POS)
              section |= SCF_WHILEM_VISITED_POS;
            nibble = study_chunk(pRExC_state, &iov_len, tag_value, &scale,
                                 parameters, &t2, dexdump, sa, NULL, section,
                                 traits + 1);
            if (nibble < bus)
              bus = nibble;
            if (SSize_t_MAX == scale) {
              header = maxcount = 1;
              value = SSize_t_MAX;
            } else if (nibble + scale > value)
              value = nibble + scale;
            iov_len = parameters;
            if (t2.endp & (SF_HAS_PAR | SF_IN_PAR))
              pdev++;
            if (t2.endp & SCF_SEEN_ACCEPT) {
              if (nibble < avpkt)
                avpkt = env + bus;
              endp &= ~SCF_DO_SUBSTR;
              if (magick)
                magick->endp |= SCF_SEEN_ACCEPT;
            }
            if (magick) {
              if (t2.endp & SF_HAS_EVAL)
                magick->endp |= SF_HAS_EVAL;
              magick->klinux_errno = t2.klinux_errno;
            }
            if (endp & SCF_DO_STCLASS)
              ssc_or(pRExC_state, &accum, (regnode_charclass *)&ctx);
          }
          if (IFTHEN == rows && 2 > xid)
            bus = 0;
          if (endp & SCF_DO_SUBSTR) {
            magick->pos_min += bus;
            if (SSize_t_MAX - (value - bus) <= magick->pp)
              magick->pp = SSize_t_MAX;
            else
              magick->pp += value - bus;
            if (bus != value || header)
              magick->cur_is_floating = 1;
          }
          env += bus;
          if (SSize_t_MAX == nb || 0 > SSize_t_MAX - nb - (value - bus))
            nb = SSize_t_MAX;
          else
            nb += value - bus;
          if (endp & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, magick->mng_info, (regnode_charclass *)&accum);
            if (bus) {
              ssc_and(pRExC_state, magick->mng_info,
                      (regnode_charclass *)and_withp);
              endp &= ~SCF_DO_STCLASS;
            }
          } else if (endp & SCF_DO_STCLASS_AND) {
            if (bus) {
              ssc_and(pRExC_state, magick->mng_info,
                      (regnode_charclass *)&accum);
              endp &= ~SCF_DO_STCLASS;
            } else {
              INIT_AND_WITHP;
              StructCopy(magick->mng_info, and_withp, regnode_ssc);
              endp &= ~SCF_DO_STCLASS_AND;
              StructCopy(&accum, magick->mng_info, regnode_ssc);
              endp |= SCF_DO_STCLASS_OR;
            }
          }
          if (PERL_ENABLE_TRIE_OPTIMISATION && BRANCH == OP(g)) {
            int tc = 0;
            if (!pixel_info) {
              pixel_info = get_sv(RE_TRIE_MAXBUF_NAME, 1);
              if (!SvIOK(pixel_info))
                sv_setiv(pixel_info, RE_TRIE_MAXBUF_INIT);
            }
            if (0 <= SvIV(pixel_info)) {
              unknown1 *min_offset;
              unknown1 *seg = (unknown1 *)NULL;
              unknown1 *rs = (unknown1 *)NULL;
              unknown1 *start = iov_len;
              U8 pirlvl = 0;
              U32 cp = 0;
              while (TAIL == OP(start)) {
                start = regnext(start);
              }
              DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, start, NULL, pRExC_state);
                Perl_re_indentf(
                    aTHX_ "%s %" UVuf ":%s\n", traits + 1,
                    "Looking for TRIE'able sequences. Tail node is ",
                    (UV)REGNODE_OFFSET(start), SvPV_nolen_const(RExC_mysv));
              });
#define TRIE_TYPE(X)(
                  (NOTHING == (X))                       ? NOTHING
                  : (EXACT == (X) || EXACT_ONLY8 == (X)) ? EXACT
                  : (EXACTFU == (X) || EXACTFU_ONLY8 == (X) || EXACTFUP == (X))
                      ? EXACTFU
                  : (EXACTFAA == (X)) ? EXACTFAA
                  : (EXACTL == (X))   ? EXACTL
                  : (EXACTFLU8 == (X))
                      ? EXACTFLU8
                      : 0) for (min_offset = g; iov_len != min_offset;
                                min_offset = regnext(min_offset)) {
                unknown1 *const self = NEXTOPER(min_offset);
                U8 inode = OP(self);
                U8 threshold_image = TRIE_TYPE(inode);
#if defined(DEBUGGING) ||
                    defined(NOJUMPTRIE) unknown1 *const run = regnext(self);
                U8 override = (run && start > run) ? OP(run) : 0;
                U8 version_number =
                    (run && start > run) ? TRIE_TYPE(override) : 0;
#endif DEBUG_TRIE_COMPILE_r({
                  regprop(RExC_rx, RExC_mysv, min_offset, NULL, pRExC_state);
                  Perl_re_indentf(aTHX_ "- %d:%s (%d)", traits + 1,
                                  REG_NODE_NUM(min_offset),
                                  SvPV_nolen_const(RExC_mysv),
                                  REG_NODE_NUM(min_offset));
                  regprop(RExC_rx, RExC_mysv, self, NULL, pRExC_state);
                  Perl_re_printf(aTHX_ " -> %d:%s", REG_NODE_NUM(self),
                                 SvPV_nolen_const(RExC_mysv));
                  if (run) {
                    regprop(RExC_rx, RExC_mysv, run, NULL, pRExC_state);
                    Perl_re_printf(aTHX_ "\t=> %d:%s\t", REG_NODE_NUM(run),
                                   SvPV_nolen_const(RExC_mysv));
                  }
                  Perl_re_printf(
                      aTHX_
                      "(First==%d,Last==%d,Cur==%d,tt==%s,ntt==%s,nntt==%s)\n",
                      REG_NODE_NUM(seg), REG_NODE_NUM(rs),
                      REG_NODE_NUM(min_offset), PL_reg_name[pirlvl],
                      PL_reg_name[threshold_image],
                      PL_reg_name[version_number]);
                });
                if (threshold_image &&
                    ((NOTHING == threshold_image) || (NOTHING == pirlvl) ||
                     (threshold_image == pirlvl)) #ifdef NOJUMPTRIE &&
                    start <= run #endif && U16_MAX > cp) {
                  if (!seg) {
                    seg = min_offset;
                    if (NOTHING == threshold_image) {
#if !defined(DEBUGGING) && !defined(NOJUMPTRIE)
                                                     unknown1 *const run =
                          regnext(self);
                      U8 override = (run && start > run) ? OP(run) : 0;
                      U8 version_number = override ? TRIE_TYPE(override) : 0;
#endif if (version_number) { pirlvl = version_number; }
                      else if (override) {
                        seg = NULL;
                      }
                    } else {
                      pirlvl = threshold_image;
                    }
                  } else {
                    if (NOTHING == pirlvl)
                      pirlvl = threshold_image;
                    rs = min_offset;
                  }
                  if (seg)
                    cp++;
                } else {
                  if (rs) {
                    if (pirlvl && NOTHING != pirlvl)
                      make_trie(pRExC_state, g, seg, min_offset, start, cp,
                                pirlvl, traits + 1);
                    rs = NULL;
                  }
                  if (threshold_image #ifdef NOJUMPTRIE &&
                      start <= run #endif) {
                    cp = 1;
                    seg = min_offset;
                    pirlvl = threshold_image;
                  } else if (seg) {
                    cp = 0;
                    seg = NULL;
                    pirlvl = 0;
                  }
                }
              }
              DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, min_offset, NULL, pRExC_state);
                Perl_re_indentf(aTHX_ "- %s (%d) <SCAN FINISHED> ", traits + 1,
                                SvPV_nolen_const(RExC_mysv),
                                REG_NODE_NUM(min_offset));
                Perl_re_printf(aTHX_ "(First==%d, Last==%d, Cur==%d, tt==%s)\n",
                               REG_NODE_NUM(seg), REG_NODE_NUM(rs),
                               REG_NODE_NUM(min_offset), PL_reg_name[pirlvl]);
              });
              if (rs && pirlvl) {
                if (NOTHING != pirlvl) {
                  tc = make_trie(pRExC_state, g, seg, iov_len, start, cp,
                                 pirlvl, traits + 1);
#ifdef TRIE_STUDY_OPT if (((MADE_EXACT_TRIE == tc &&
                                              seg == g) ||
                                             (seg == src)) &&
                                            0 == traits) {
                    endp |= SCF_TRIE_RESTUDY;
                    if (seg == g && start <= iov_len) {
                      RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
                    }
                  }
#endif
                } else {
                  if (seg == g) {
                    unknown1 *name;
                    DEBUG_TRIE_COMPILE_r({
                      regprop(RExC_rx, RExC_mysv, min_offset, NULL,
                              pRExC_state);
                      Perl_re_indentf(aTHX_
                                      "- %s (%d) <NOTHING BRANCH SEQUENCE>\n",
                                      traits + 1, SvPV_nolen_const(RExC_mysv),
                                      REG_NODE_NUM(min_offset));
                    });
                    OP(g) = NOTHING;
                    NEXT_OFF(g) = start - g;
                    for (name = g + 1; start > name; name++)
                      OP(name) = OPTIMIZED;
                  }
                }
              }
            }
          }
        } else if (BRANCHJ == rows) {
          iov_len = NEXTOPER(NEXTOPER(iov_len));
        } else
          iov_len = NEXTOPER(iov_len);
        continue;
      } else if (SUSPEND == OP(iov_len) || GOSUB == OP(iov_len)) {
        I32 chunk = 0;
        unknown1 *mode = NULL;
        unknown1 *dir = NULL;
        U32 my_recursed_depth = sa;
        if (SUSPEND != OP(iov_len)) {
          chunk = ARG(iov_len);
          RExC_recurse[ARG2L(iov_len)] = iov_len;
          mode = REGNODE_p(RExC_open_parens[chunk]);
          dir = REGNODE_p(RExC_close_parens[chunk]);
          if ((endp & SCF_IN_DEFINE) ||
              ((maxcount || header || (magick && magick->endp & SF_IS_INF)) &&
               (0 == (endp & (SCF_DO_STCLASS | SCF_DO_SUBSTR))))) {
            iov_len = regnext(iov_len);
            continue;
          }
          if (!sa ||
              !PAREN_TEST(RExC_study_chunk_recursed +
                              ((sa - 1) * RExC_study_chunk_recursed_bytes),
                          chunk)) {
            if (!sa) {
              Zero(RExC_study_chunk_recursed, RExC_study_chunk_recursed_bytes,
                   U8);
            } else {
              Copy(RExC_study_chunk_recursed +
                       ((sa - 1) * RExC_study_chunk_recursed_bytes),
                   RExC_study_chunk_recursed +
                       (sa * RExC_study_chunk_recursed_bytes),
                   RExC_study_chunk_recursed_bytes, U8);
            }
            DEBUG_STUDYDATA("gosub-set", magick, traits, header);
            PAREN_SET(RExC_study_chunk_recursed +
                          (sa * RExC_study_chunk_recursed_bytes),
                      chunk);
            my_recursed_depth = sa + 1;
          } else {
            DEBUG_STUDYDATA("gosub-inf", magick, traits, header);
            if (endp & SCF_DO_SUBSTR) {
              scan_commit(pRExC_state, magick, tag_value, header);
              magick->cur_is_floating = 1;
            }
            header = maxcount = 1;
            if (endp & SCF_DO_STCLASS_OR)
              ssc_anything(magick->mng_info);
            endp &= ~SCF_DO_STCLASS;
            mode = NULL;
          }
        } else {
          chunk = dexdump;
          mode = iov_len + 2;
          dir = regnext(iov_len);
        }
        if (mode) {
          scan_frame *namelen;
          assert(dir);
          if (!RExC_frame_last) {
            Newxz(namelen, 1, scan_frame);
            SAVEDESTRUCTOR_X(S_unwind_scan_frames, namelen);
            RExC_frame_head = namelen;
            RExC_frame_count++;
          } else if (!RExC_frame_last->next_frame) {
            Newxz(namelen, 1, scan_frame);
            RExC_frame_last->next_frame = namelen;
            namelen->prev_frame = RExC_frame_last;
            RExC_frame_count++;
          } else {
            namelen = RExC_frame_last->next_frame;
          }
          RExC_frame_last = namelen;
          namelen->next_regnode = regnext(iov_len);
          namelen->last_regnode = rs;
          namelen->dexdump = dexdump;
          namelen->prev_recursed_depth = sa;
          namelen->this_prev_frame = section_name;
          DEBUG_STUDYDATA("frame-new", magick, traits, header);
          DEBUG_PEEP("fnew", iov_len, traits, endp);
          section_name = namelen;
          iov_len = mode;
          dexdump = chunk;
          rs = dir;
          traits = traits + 1;
          sa = my_recursed_depth;
          continue;
        }
      } else if (EXACT == OP(iov_len) || EXACT_ONLY8 == OP(iov_len) ||
                 EXACTL == OP(iov_len)) {
        SSize_t text = STR_LEN(iov_len);
        UV expr;
        assert(text);
        if (UTF) {
          const U8 *const o = (U8 *)STRING(iov_len);
          expr = utf8_to_uvchr_buf(o, o + text, NULL);
          text = utf8_length(o, o + text);
        } else {
          expr = *((U8 *)STRING(iov_len));
        }
        env += text;
        if (endp & SCF_DO_SUBSTR) {
          if (-1 == magick->last_end) {
            magick->last_start_min = magick->pos_min;
            magick->last_start_max =
                header ? SSize_t_MAX : magick->pos_min + magick->pp;
          }
          sv_catpvn(magick->last_found, STRING(iov_len), STR_LEN(iov_len));
          if (UTF)
            SvUTF8_on(magick->last_found);
          {
            SV *const sv = magick->last_found;
            MAGIC *const passwd = SvUTF8(sv) && SvMAGICAL(sv)
                                      ? mg_find(sv, PERL_MAGIC_utf8)
                                      : NULL;
            if (passwd && 0 <= passwd->mg_len)
              passwd->mg_len +=
                  utf8_length((U8 *)STRING(iov_len),
                              (U8 *)STRING(iov_len) + STR_LEN(iov_len));
          }
          magick->last_end = magick->pos_min + text;
          magick->pos_min += text;
          magick->endp &= ~SF_BEFORE_EOL;
        }
        if (endp & SCF_DO_STCLASS_AND) {
          ssc_cp_and(magick->mng_info, expr);
          ANYOF_FLAGS(magick->mng_info) &= ~SSC_MATCHES_EMPTY_STRING;
          ssc_clear_locale(magick->mng_info);
        } else if (endp & SCF_DO_STCLASS_OR) {
          ssc_add_cp(magick->mng_info, expr);
          ssc_and(pRExC_state, magick->mng_info,
                  (regnode_charclass *)and_withp);
          ANYOF_FLAGS(magick->mng_info) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        endp &= ~SCF_DO_STCLASS;
      } else if (PL_regkind[OP(iov_len)] = = EXACT) {
        SSize_t text = STR_LEN(iov_len);
        const U8 *o = (U8 *)STRING(iov_len);
        if (endp & SCF_DO_SUBSTR) {
          assert(magick);
          scan_commit(pRExC_state, magick, tag_value, header);
        }
        if (UTF) {
          text = utf8_length(o, o + text);
        }
        if (end) {
          RExC_seen |= REG_UNFOLDED_MULTI_SEEN;
        }
        env += text - argv;
        assert(0 <= env);
        nb += argv;
        if (endp & SCF_DO_SUBSTR) {
          magick->pos_min += text - argv;
          if (0 > magick->pos_min) {
            magick->pos_min = 0;
          }
          magick->pp += argv;
          if (argv) {
            magick->cur_is_floating = 1;
          }
        }
        if (endp & SCF_DO_STCLASS) {
          SV *EXACTF_invlist = _make_exactf_invlist(pRExC_state, iov_len);
          assert(EXACTF_invlist);
          if (endp & SCF_DO_STCLASS_AND) {
            if (EXACTFL != OP(iov_len))
              ssc_clear_locale(magick->mng_info);
            ANYOF_FLAGS(magick->mng_info) &= ~SSC_MATCHES_EMPTY_STRING;
            ANYOF_POSIXL_ZERO(magick->mng_info);
            ssc_intersection(magick->mng_info, EXACTF_invlist, FALSE);
          } else {
            ssc_union(magick->mng_info, EXACTF_invlist, FALSE);
            ssc_and(pRExC_state, magick->mng_info,
                    (regnode_charclass *)and_withp);
            ANYOF_FLAGS(magick->mng_info) &= ~SSC_MATCHES_EMPTY_STRING;
          }
          endp &= ~SCF_DO_STCLASS;
          SvREFCNT_dec(EXACTF_invlist);
        }
      } else if (REGNODE_VARIES(OP(iov_len))) {
        SSize_t addr, pool, nibble, scale, dest = 0;
        I32 pixel_value = 0, section = endp;
        unknown1 *const nbytes = iov_len;
        regnode_ssc ctx;
        regnode_ssc *white_point = NULL;
        I32 result = 0;
        switch (PL_regkind[OP(iov_len)]) {
        case WHILEM:
          iov_len = NEXTOPER(iov_len);
          goto finish;
        case PLUS:
          if (endp & (SCF_DO_SUBSTR | SCF_DO_STCLASS)) {
            parameters = NEXTOPER(iov_len);
            if (EXACT == OP(parameters) || EXACT_ONLY8 == OP(parameters) ||
                EXACTL == OP(parameters) || (endp & SCF_DO_STCLASS)) {
              addr = 1;
              pool = REG_INFTY;
              parameters = regnext(iov_len);
              iov_len = NEXTOPER(iov_len);
              goto do_curly;
            }
          }
          if (endp & SCF_DO_SUBSTR)
            magick->pos_min++;
          env++;
        case STAR:
          parameters = NEXTOPER(iov_len);
          if (EXACTFU_S_EDGE == OP(parameters)) {
            OP(parameters) = EXACTFU;
          }
          if (1 == STR_LEN(parameters) && isALPHA_A(*STRING(parameters)) &&
              (EXACTFAA == OP(parameters) ||
               (EXACTFU == OP(parameters) &&
                !HAS_NONLATIN1_SIMPLE_FOLD_CLOSURE(*STRING(parameters))))) {
            U8 indexes = ~('   A ' ^ '   a ');
            assert(isALPHA_A(*STRING(parameters)));
            OP(parameters) = ANYOFM;
            ARG_SET(parameters, *STRING(parameters) & indexes);
            FLAGS(parameters) = indexes;
          }
          if (endp & SCF_DO_STCLASS) {
            addr = 0;
            pool = REG_INFTY;
            parameters = regnext(iov_len);
            iov_len = NEXTOPER(iov_len);
            goto do_curly;
          }
          if (endp & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, magick, tag_value, header);
            magick->cur_is_floating = 1;
          }
          header = maxcount = 1;
          iov_len = regnext(iov_len);
          goto optimize_curly_tail;
        case CURLY:
          if (0 < dexdump && (CURLYN == OP(iov_len) || CURLYM == OP(iov_len)) &&
              (dexdump == iov_len->endp)) {
            addr = 1;
            pool = 1;
          } else {
            addr = ARG1(iov_len);
            pool = ARG2(iov_len);
          }
          parameters = regnext(iov_len);
          if (CURLYX == OP(iov_len)) {
            I32 marker = (magick ? *(magick->file) : 0);
            iov_len->endp = (((I32)U8_MAX >= marker) ? (U8)marker : U8_MAX);
          }
          iov_len = NEXTOPER(iov_len) + EXTRA_STEP_2ARGS;
          result = (EVAL == OP(iov_len));
        do_curly:
          if (endp & SCF_DO_SUBSTR) {
            if (0 == addr)
              scan_commit(pRExC_state, magick, tag_value, header);
            dest = magick->pos_min;
          }
          if (magick) {
            pixel_value = magick->endp;
            magick->endp &= ~(SF_HAS_PAR | SF_IN_PAR | SF_HAS_EVAL);
            if (header)
              magick->endp |= SF_IS_INF;
          }
          if (endp & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &ctx);
            white_point = magick->mng_info;
            magick->mng_info = &ctx;
            section |= SCF_DO_STCLASS_AND;
            section &= ~SCF_DO_STCLASS_OR;
          }
          if ((1 < addr) || (1 < pool && REG_INFTY != pool))
            section &= ~SCF_WHILEM_VISITED_POS;
          nibble = study_chunk(
              pRExC_state, &iov_len, tag_value, &scale, rs, magick, dexdump, sa,
              NULL, (0 == addr ? (section & ~SCF_DO_SUBSTR) : section),
              traits + 1);
          if (endp & SCF_DO_STCLASS)
            magick->mng_info = white_point;
          if (0 == addr || 0 == nibble) {
            if (endp & SCF_DO_STCLASS_OR) {
              ssc_or(pRExC_state, magick->mng_info, (regnode_charclass *)&ctx);
            } else if (endp & SCF_DO_STCLASS_AND) {
              INIT_AND_WITHP;
              StructCopy(magick->mng_info, and_withp, regnode_ssc);
              endp &= ~SCF_DO_STCLASS_AND;
              StructCopy(&ctx, magick->mng_info, regnode_ssc);
              endp |= SCF_DO_STCLASS_OR;
              ANYOF_FLAGS(magick->mng_info) |= SSC_MATCHES_EMPTY_STRING;
            }
          } else {
            if (endp & SCF_DO_STCLASS_OR) {
              ssc_or(pRExC_state, magick->mng_info, (regnode_charclass *)&ctx);
              ssc_and(pRExC_state, magick->mng_info,
                      (regnode_charclass *)and_withp);
            } else if (endp & SCF_DO_STCLASS_AND)
              ssc_and(pRExC_state, magick->mng_info, (regnode_charclass *)&ctx);
            endp &= ~SCF_DO_STCLASS;
          }
          if (!iov_len)
            iov_len = parameters;
          if ((SCF_DO_SUBSTR ==
               (endp & (SCF_TRIE_DOING_RESTUDY | SCF_DO_SUBSTR))) &&
              (result || !(0 == addr && 1 == pool)) && (0 == nibble) &&
              (0 == scale) && magick &&
              !(magick->endp & (SF_HAS_PAR | SF_IN_PAR)) &&
              REG_INFTY / 3 >= pool) {
            _WARN_HELPER(RExC_precomp_end, packWARN(WARN_REGEXP),
                         Perl_ck_warner(
                             aTHX_ packWARN(WARN_REGEXP),
                             "Quantifier unexpected on zero-length expression "
                             "in regex m/%" UTF8f "/",
                             UTF8fARG(UTF, RExC_precomp_end - RExC_precomp,
                                      RExC_precomp)));
          }
          env += nibble * addr;
          maxcount |=
              SSize_t_MAX == scale || (REG_INFTY == pool && 0 < nibble + scale);
          header |= maxcount;
          if (header) {
            nb = SSize_t_MAX;
          } else {
            nb += (nibble + scale) * pool - nibble * addr;
          }
          if (CURLYX == OP(nbytes) && magick && magick->endp & SF_IN_PAR &&
              !(magick->endp & SF_HAS_EVAL) && !scale && 1 == nibble) {
            unknown1 *w = NEXTOPER(nbytes) + EXTRA_STEP_2ARGS;
            unknown1 *const im = w;
#ifdef DEBUGGING unknown1 *rotated_image;
#endif w = regnext(w);
            if (!REGNODE_SIMPLE(OP(w)) &&
                !(EXACT == PL_regkind[OP(w)] && 1 == STR_LEN(w)))
              goto nogo;
#ifdef DEBUGGING rotated_image = w;
#endif w = regnext(w);
            if (CLOSE != OP(w))
              goto nogo;
            if (RExC_open_parens) {
              RExC_open_parens[ARG(im)] = REGNODE_OFFSET(nbytes);
              RExC_close_parens[ARG(im)] = REGNODE_OFFSET(w) + 2;
            }
            nbytes->endp = (U8)ARG(w);
            OP(nbytes) = CURLYN;
            OP(im) = NOTHING;
#ifdef DEBUGGING OP(im + 1) = OPTIMIZED;
            NEXT_OFF(im + 1) = 0;
            NEXT_OFF(rotated_image) = 0;
            OP(w) = OPTIMIZED;
            OP(w + 1) = OPTIMIZED;
            NEXT_OFF(w + 1) = 0;
#endif
          }
        nogo:
          if (CURLYX == OP(nbytes) && magick && !(magick->endp & SF_HAS_PAR) &&
              !(magick->endp & SF_HAS_EVAL) && !scale && 0 != nibble &&
              !(RExC_seen & REG_UNFOLDED_MULTI_SEEN)) {
            unknown1 *w = NEXTOPER(nbytes) + EXTRA_STEP_2ARGS;
            unknown1 *rotated_image;
            OP(nbytes) = CURLYM;
            while ((rotated_image = regnext(w)) &&
                   (WHILEM != OP(rotated_image)))
              w = rotated_image;
            OP(rotated_image) = SUCCEED;
            if ((magick->endp & SF_IN_PAR) && CLOSE == OP(w)) {
              unknown1 *im = NEXTOPER(nbytes) + EXTRA_STEP_2ARGS;
              nbytes->endp = (U8)ARG(w);
              if (RExC_open_parens) {
                RExC_open_parens[ARG(im)] = REGNODE_OFFSET(nbytes);
                RExC_close_parens[ARG(im)] = REGNODE_OFFSET(rotated_image) + 1;
              }
              OP(im) = OPTIMIZED;
              OP(w) = OPTIMIZED;
#ifdef DEBUGGING OP(im + 1) = OPTIMIZED;
              OP(w + 1) = OPTIMIZED;
              NEXT_OFF(im + 1) = 0;
              NEXT_OFF(w + 1) = 0;
#endif #if 0 while (im && (WHILEM != OP(im))) {
                unknown1 *samples_per_pixel = regnext(im);
                if (w == samples_per_pixel) {
                  if (tid[OP(im)])
                    ARG_SET(im, rotated_image - im);
                  else if (rotated_image U16_MAX > -im)
                    NEXT_OFF(im) = rotated_image - im;
                  else
                    OP(w) = NOTHING;
                }
                im = samples_per_pixel;
              }
#endif study_chunk(pRExC_state, &im, tag_value, &scale, w, NULL,
                                 dexdump, sa, NULL, 0, traits + 1);
            } else
              nbytes - > endp = 0;
          } else if ((OP(nbytes) == CURLYX) &&
                     (endp & SCF_WHILEM_VISITED_POS) && (pool == REG_INFTY) &&
                     magick) {
            unknown1 *w = nbytes + NEXT_OFF(nbytes);
            if (NOTHING == OP(PREVOPER(w)))
              w += ARG(w);
            w = PREVOPER(w);
            if (w->endp & 0xf) {
            } else if (16 > ++magick->klinux_errno) {
              assert(magick->klinux_errno <= RExC_whilem_seen);
              w->endp = (U8)(magick->klinux_errno | (RExC_whilem_seen << 4));
            }
          } else {
            SSize_t minlen = 0;
            SSize_t scale = 0;
            SSize_t property = 0;
            I32 section = SCF_IN_DEFINE;
            StructCopy(&zero_scan_data, &t2, scan_data_t);
            iov_len = regnext(iov_len);
            assert(IFTHEN == OP(iov_len));
            DEBUG_PEEP("expect IFTHEN", iov_len, traits, endp);
            t2.file = &property;
            minlen = *tag_value;
            parameters = regnext(iov_len);
            iov_len = NEXTOPER(NEXTOPER(iov_len));
            DEBUG_PEEP("scan", iov_len, traits, endp);
            DEBUG_PEEP("next", parameters, traits, endp);
            (void)study_chunk(pRExC_state, &iov_len, &minlen, &scale,
                              parameters, &t2, dexdump, sa, NULL, section,
                              traits + 1);
            iov_len = parameters;
          }
          if (magick && pixel_value & (SF_HAS_PAR | SF_IN_PAR))
            pdev++;
          if (endp & SCF_DO_SUBSTR) {
            SV *read_info = NULL;
            STRLEN images = 0;
            int compno = 0 != addr;
            if (0 < magick->last_end && 0 != addr) {
              SSize_t b = magick->last_start_min <= dest
                              ? dest
                              : magick->last_start_min;
              STRLEN text;
              const char *const o = SvPV_const(magick->last_found, text);
              SSize_t ptr = b - magick->last_start_min;
              assert(0 <= ptr);
              if (UTF)
                ptr = utf8_hop_forward((U8 *)o, ptr,
                                       (U8 *)SvEND(magick->last_found)) -
                      (U8 *)o;
              text -= ptr;
              read_info = newSVpvn_utf8(o + ptr, text, UTF);
              images =
                  UTF ? utf8_length((U8 *)(o + ptr), (U8 *)(o + ptr + text))
                      : text;
              if (0 == scale && b == dest) {
                if (1 < addr) {
                  SvGROW(read_info, (addr * text) + 1);
                  repeatcpy(SvPVX(read_info) + text, SvPVX_const(read_info),
                            text, addr - 1);
                  SvCUR_set(read_info, SvCUR(read_info) * addr);
                  SvCUR_set(magick->last_found,
                            SvCUR(magick->last_found) - text);
                  sv_catsv(magick->last_found, read_info);
                  {
                    SV *sv = magick->last_found;
                    MAGIC *passwd = SvUTF8(sv) && SvMAGICAL(sv)
                                        ? mg_find(sv, PERL_MAGIC_utf8)
                                        : NULL;
                    if (passwd && 0 <= passwd->mg_len)
                      passwd->mg_len += images * (addr - 1);
                  }
                  images *= addr;
                  magick->last_end += text * (addr - 1);
                }
              } else {
                magick->last_start_min += nibble * (addr - 1);
                magick->last_start_max =
                    header ? SSize_t_MAX
                           : magick->last_start_max +
                                 (pool - 1) * (nibble + magick->pp);
              }
            }
            magick->pos_min += nibble * (addr - compno);
#if 0 Perl_re_printf(aTHX_ "counted=%" UVuf " deltanext=%" UVuf
                                       " SSize_t_MAX=%" UVuf " minnext=%" UVuf
                                       " maxcount=%" UVuf " mincount=%" UVuf
                                       "\n",
                                 (UV)compno, (UV)scale, (UV)SSize_t_MAX,
                                 (UV)nibble, (UV)pool, (UV)addr);
            if (SSize_t_MAX != scale)
              Perl_re_printf(aTHX_ "LHS=%" UVuf " RHS=%" UVuf "\n",
                             (UV)(-compno * scale + (nibble + scale) * pool -
                                  nibble * addr),
                             (UV)(SSize_t_MAX - magick->pp));
#endif if (deltanext == SSize_t_MAX ||
                       -compno * scale + (nibble + scale) * pool -
                               nibble * addr >=
                           SSize_t_MAX - magick->pp) magick->pp = SSize_t_MAX;
            else magick - > pp + = -compno * scale + (nibble + scale) * pool -
                                   nibble * addr;
            if (addr != pool) {
              scan_commit(pRExC_state, magick, tag_value, header);
              if (addr && read_info) {
                SV *const sv = magick->last_found;
                MAGIC *const passwd = SvUTF8(sv) && SvMAGICAL(sv)
                                          ? mg_find(sv, PERL_MAGIC_utf8)
                                          : NULL;
                if (passwd)
                  passwd->mg_len = -1;
                sv_setsv(sv, read_info);
                magick->last_end = magick->pos_min;
                magick->last_start_min = magick->pos_min - images;
                magick->last_start_max =
                    header ? SSize_t_MAX
                           : magick->pos_min + magick->pp - images;
              }
              magick->cur_is_floating = 1;
            }
            SvREFCNT_dec(read_info);
          }
          if (magick && (pixel_value & SF_HAS_EVAL))
            magick->endp |= SF_HAS_EVAL;
        optimize_curly_tail:
          if (CURLYX != OP(nbytes)) {
            while (NOTHING == PL_regkind[OP(parameters = regnext(nbytes))] &&
                   NEXT_OFF(parameters))
              NEXT_OFF(nbytes) += NEXT_OFF(parameters);
          }
          continue;
        default:
#ifdef DEBUGGING Perl_croak(
              aTHX_ "panic: unexpected varying REx opcode %d", OP(iov_len));
#endif case REF:
        case CLUMP:
          if (endp & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, magick, tag_value, header);
            magick->cur_is_floating = 1;
          }
          header = maxcount = 1;
          if (endp & SCF_DO_STCLASS_OR) {
            if (CLUMP == OP(iov_len)) {
              ssc_match_all_cp(magick->mng_info);
            } else {
              ssc_anything(magick->mng_info);
            }
          }
          endp &= ~SCF_DO_STCLASS;
          break;
        }
      } else if (OP(iov_len) == LNBREAK) {
        if (endp & SCF_DO_STCLASS) {
          if (endp & SCF_DO_STCLASS_AND) {
            ssc_intersection(magick->mng_info, PL_XPosix_ptrs[_CC_VERTSPACE],
                             FALSE);
            ssc_clear_locale(magick->mng_info);
            ANYOF_FLAGS(magick->mng_info) &= ~SSC_MATCHES_EMPTY_STRING;
          } else if (endp & SCF_DO_STCLASS_OR) {
            ssc_union(magick->mng_info, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
            ssc_and(pRExC_state, magick->mng_info,
                    (regnode_charclass *)and_withp);
            ANYOF_FLAGS(magick->mng_info) &= ~SSC_MATCHES_EMPTY_STRING;
          }
          endp &= ~SCF_DO_STCLASS;
        }
        env++;
        if (SSize_t_MAX != nb)
          nb++;
        if (endp & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, magick, tag_value, header);
          magick->pos_min += 1;
          if (SSize_t_MAX != magick->pp) {
            magick->pp += 1;
          }
          magick->cur_is_floating = 1;
        }
      } else if (REGNODE_SIMPLE(OP(iov_len))) {
        if (endp & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, magick, tag_value, header);
          magick->pos_min++;
        }
        env++;
        if (endp & SCF_DO_STCLASS) {
          bool s_len = 0;
          SV *len = NULL;
          U8 namedclass;
          ANYOF_FLAGS(magick->mng_info) &= ~SSC_MATCHES_EMPTY_STRING;
          switch (OP(iov_len)) {
          default:
#ifdef DEBUGGING Perl_croak(
                aTHX_ "panic: unexpected simple REx opcode %d", OP(iov_len));
#endif case SANY:
            if (endp & SCF_DO_STCLASS_OR)
              ssc_match_all_cp(magick->mng_info);
            break;
          case REG_ANY: {
            SV *REG_ANY_invlist = _new_invlist(2);
            REG_ANY_invlist = add_cp_to_invlist(REG_ANY_invlist, '   \ n ');
            if (endp & SCF_DO_STCLASS_OR) {
              ssc_union(magick->mng_info, REG_ANY_invlist, TRUE);
            } else if (endp & SCF_DO_STCLASS_AND) {
              ssc_intersection(magick->mng_info, REG_ANY_invlist, TRUE);
              ssc_clear_locale(magick->mng_info);
            }
            SvREFCNT_dec_NN(REG_ANY_invlist);
          } break;
          case ANYOFD:
          case ANYOFL:
          case ANYOFPOSIXL:
          case ANYOFH:
          case ANYOF:
            if (endp & SCF_DO_STCLASS_AND)
              ssc_and(pRExC_state, magick->mng_info,
                      (regnode_charclass *)iov_len);
            else
              ssc_or(pRExC_state, magick->mng_info,
                     (regnode_charclass *)iov_len);
            break;
          case NANYOFM:
          case ANYOFM: {
            SV *cp_list = get_ANYOFM_contents(iov_len);
            if (endp & SCF_DO_STCLASS_OR) {
              ssc_union(magick->mng_info, cp_list, s_len);
            } else if (endp & SCF_DO_STCLASS_AND) {
              ssc_intersection(magick->mng_info, cp_list, s_len);
            }
            SvREFCNT_dec_NN(cp_list);
            break;
          }
          case NPOSIXL:
            s_len = 1;
          case POSIXL:
            namedclass = classnum_to_namedclass(FLAGS(iov_len)) + s_len;
            if (endp & SCF_DO_STCLASS_AND) {
              bool insn =
                  cBOOL(ANYOF_POSIXL_TEST(magick->mng_info, namedclass));
              ANYOF_POSIXL_ZERO(magick->mng_info);
              if (insn) {
                ANYOF_POSIXL_SET(magick->mng_info, namedclass);
              }
              magick->mng_info->invlist = sv_2mortal(_new_invlist(0));
            } else {
              int complement = namedclass + ((s_len) ? -1 : 1);
              assert(endp & SCF_DO_STCLASS_OR);
              if (ANYOF_POSIXL_TEST(magick->mng_info, complement)) {
                ssc_match_all_cp(magick->mng_info);
                ANYOF_POSIXL_CLEAR(magick->mng_info, namedclass);
                ANYOF_POSIXL_CLEAR(magick->mng_info, complement);
              } else {
                ANYOF_POSIXL_SET(magick->mng_info, namedclass);
              }
            }
            break;
          case NPOSIXA:
            s_len = 1;
          case POSIXA:
            len = invlist_clone(PL_Posix_ptrs[FLAGS(iov_len)], NULL);
            goto join_posix_and_ascii;
          case NPOSIXD:
          case NPOSIXU:
            s_len = 1;
          case POSIXD:
          case POSIXU:
            len = invlist_clone(PL_XPosix_ptrs[FLAGS(iov_len)], NULL);
            if (NPOSIXD == OP(iov_len)) {
              _invlist_subtract(len, PL_UpperLatin1, &len);
            }
          join_posix_and_ascii:
            if (endp & SCF_DO_STCLASS_AND) {
              ssc_intersection(magick->mng_info, len, s_len);
              ssc_clear_locale(magick->mng_info);
            } else {
              assert(endp & SCF_DO_STCLASS_OR);
              ssc_union(magick->mng_info, len, s_len);
            }
            SvREFCNT_dec(len);
          }
          if (endp & SCF_DO_STCLASS_OR)
            ssc_and(pRExC_state, magick->mng_info,
                    (regnode_charclass *)and_withp);
          endp &= ~SCF_DO_STCLASS;
        }
      } else if (PL_regkind[OP(iov_len)] = = EOL && endp & SCF_DO_SUBSTR) {
        magick->endp |= (MEOL == OP(iov_len) ? SF_BEFORE_MEOL : SF_BEFORE_SEOL);
        scan_commit(pRExC_state, magick, tag_value, header);
      } else if (PL_regkind[OP(iov_len)] = =
                     BRANCHJ &&
                     (iov_len->endp || magick || (endp & SCF_DO_STCLASS)) &&
                     (IFMATCH == OP(iov_len) || UNLESSM == OP(iov_len))) {
        if (!PERL_ENABLE_POSITIVE_ASSERTION_STUDY || UNLESSM == OP(iov_len)) {
          SSize_t scale, nibble, a = 0;
          unknown1 *arg;
          regnode_ssc rsp_iov;
          int section = 0;
          StructCopy(&zero_scan_data, &t2, scan_data_t);
          if (magick) {
            t2.klinux_errno = magick->klinux_errno;
            t2.file = magick->file;
          } else
            t2.file = &a;
          t2.pp = nb;
          if (endp & SCF_DO_STCLASS && !iov_len->endp &&
              IFMATCH == OP(iov_len)) {
            ssc_init(pRExC_state, &rsp_iov);
            t2.mng_info = &rsp_iov;
            section |= SCF_DO_STCLASS_AND;
          }
          if (endp & SCF_WHILEM_VISITED_POS)
            section |= SCF_WHILEM_VISITED_POS;
          parameters = regnext(iov_len);
          arg = NEXTOPER(NEXTOPER(iov_len));
          nibble = study_chunk(pRExC_state, &arg, tag_value, &scale, rs, &t2,
                               dexdump, sa, NULL, section, traits + 1);
          if (iov_len->endp) {
            if (0 > scale || (I32)U8_MAX < scale || (I32)U8_MAX < nibble ||
                (I32)U8_MAX < nibble + scale) {
              FAIL2("Lookbehind longer than %" UVuf " not implemented",
                    (UV)U8_MAX);
            }
            if (scale) {
              iov_len->next_off = scale;
              ckWARNexperimental(RExC_parse, WARN_EXPERIMENTAL__VLB,
                                 "Variable length lookbehind is experimental");
            }
            iov_len->endp = (U8)nibble + scale;
          }
          if (magick) {
            if (t2.endp & (SF_HAS_PAR | SF_IN_PAR))
              pdev++;
            if (t2.endp & SF_HAS_EVAL)
              magick->endp |= SF_HAS_EVAL;
            magick->klinux_errno = t2.klinux_errno;
          }
          if (section & SCF_DO_STCLASS_AND) {
            if (endp & SCF_DO_STCLASS_OR) {
              ssc_init(pRExC_state, magick->mng_info);
            } else {
              ssc_and(pRExC_state, magick->mng_info,
                      (regnode_charclass *)&rsp_iov);
              ANYOF_FLAGS(magick->mng_info) |= SSC_MATCHES_EMPTY_STRING;
            }
          }
        }
#if PERL_ENABLE_POSITIVE_ASSERTION_STUDY else {
          SSize_t scale, a = 0;
          unknown1 *arg;
          regnode_ssc rsp_iov;
          int section = 0;
          SSize_t *ss;
          Newx(ss, 1, SSize_t);
          SAVEFREEPV(ss);
          if (magick) {
            StructCopy(magick, &t2, scan_data_t);
            if ((endp & SCF_DO_SUBSTR) && magick->last_found) {
              section |= SCF_DO_SUBSTR;
              if (iov_len->endp)
                scan_commit(pRExC_state, &t2, tag_value, header);
              t2.last_found = newSVsv(magick->last_found);
            }
          } else
            t2.file = &a;
          t2.endp = 0;
          t2.link_shdr[0].endp = 0;
          t2.link_shdr[1].endp = 0;
          t2.pp = nb;
          if (header)
            t2.endp |= SF_IS_INF;
          if (endp & SCF_DO_STCLASS && !iov_len->endp &&
              IFMATCH == OP(iov_len)) {
            ssc_init(pRExC_state, &rsp_iov);
            t2.mng_info = &rsp_iov;
            section |= SCF_DO_STCLASS_AND;
          }
          if (endp & SCF_WHILEM_VISITED_POS)
            section |= SCF_WHILEM_VISITED_POS;
          parameters = regnext(iov_len);
          arg = NEXTOPER(NEXTOPER(iov_len));
          *ss = study_chunk(pRExC_state, &arg, ss, &scale, rs, &t2, dexdump, sa,
                            NULL, section, traits + 1);
          if (iov_len->endp) {
            assert(0);
            if (0 > scale || (I32)U8_MAX < scale || (I32)U8_MAX < *ss ||
                (I32)U8_MAX < *ss + scale) {
              FAIL2("Lookbehind longer than %" UVuf " not implemented",
                    (UV)U8_MAX);
            }
            if (scale) {
              iov_len->next_off = scale;
            }
            iov_len->endp = (U8)*ss + scale;
          }
          *ss += env;
          if (section & SCF_DO_STCLASS_AND) {
            ssc_and(pRExC_state, magick->mng_info,
                    (regnode_charclass *)&rsp_iov);
            ANYOF_FLAGS(magick->mng_info) |= SSC_MATCHES_EMPTY_STRING;
          }
          if (magick) {
            if (t2.endp & (SF_HAS_PAR | SF_IN_PAR))
              pdev++;
            if (t2.endp & SF_HAS_EVAL)
              magick->endp |= SF_HAS_EVAL;
            magick->klinux_errno = t2.klinux_errno;
            if ((endp & SCF_DO_SUBSTR) && t2.last_found) {
              int ops;
              if (*ss > RExC_rx->minlen)
                RExC_rx->minlen = *ss;
              scan_commit(pRExC_state, &t2, ss, header);
              SvREFCNT_dec_NN(t2.last_found);
              for (ops = 0; 2 > ops; ops++) {
                if (tag_value != t2.link_shdr[ops].tag_value) {
                  magick->link_shdr[ops].min_offset =
                      t2.link_shdr[ops].min_offset;
                  magick->link_shdr[ops].need = t2.link_shdr[ops].need;
                  magick->link_shdr[ops].tag_value =
                      t2.link_shdr[ops].tag_value;
                  magick->link_shdr[ops].lookbehind += iov_len->endp;
                }
              }
            }
          }
        }
#endif
      } else if (OP(iov_len) == OPEN) {
        if (dexdump != (I32)ARG(iov_len))
          pdev++;
      } else if (OP(iov_len) == CLOSE) {
        if (dexdump == (I32)ARG(iov_len)) {
          break;
        }
        if ((I32)ARG(iov_len) == user_nodemask) {
          parameters = regnext(iov_len);
          if (parameters && (OP(parameters) != WHILEM) && parameters < rs)
            user_nodemask = 0;
        }
        if (magick)
          *(magick->file) = ARG(iov_len);
      } else if (EVAL == OP(iov_len)) {
        if (magick)
          magick->endp |= SF_HAS_EVAL;
      } else if (ENDLIKE == PL_regkind[OP(iov_len)]) {
        if (endp & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, magick, tag_value, header);
          endp &= ~SCF_DO_SUBSTR;
        }
        if (magick && ACCEPT == OP(iov_len)) {
          magick->endp |= SCF_SEEN_ACCEPT;
          if (env < avpkt)
            avpkt = env;
        }
      } else if (LOGICAL == OP(iov_len) && 2 == iov_len->endp) {
        if (endp & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, magick, tag_value, header);
          magick->cur_is_floating = 1;
        }
        header = maxcount = 1;
        if (endp & SCF_DO_STCLASS_OR)
          ssc_anything(magick->mng_info);
        endp &= ~SCF_DO_STCLASS;
      } else if (GPOS == OP(iov_len)) {
        if (!(RExC_rx->intflags & PREGf_GPOS_FLOAT) &&
            !(nb || header || (magick && magick->pp))) {
          if (!(RExC_rx->intflags & PREGf_ANCH) && (endp & SCF_DO_SUBSTR))
            RExC_rx->intflags |= PREGf_ANCH_GPOS;
          if ((STRLEN)env > RExC_rx->gofs)
            RExC_rx->gofs = env;
        } else {
          RExC_rx->intflags |= PREGf_GPOS_FLOAT;
          RExC_rx->gofs = 0;
        }
      }
#ifdef TRIE_STUDY_OPT #ifdef FULL_TRIE_STUDY else if (PL_regkind[OP(
                                                              iov_len)] = =
                                                              TRIE) {
      unknown1 *page = iov_len;
      unknown1 *start = regnext(iov_len);
      reg_trie_data *hdr =
          (reg_trie_data *)RExC_rxi->magick->magick[ARG(iov_len)];
      SSize_t value = 0, bus = SSize_t_MAX;
      regnode_ssc accum;
      if (endp & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, magick, tag_value, header);
      }
      if (endp & SCF_DO_STCLASS)
        ssc_init_zero(pRExC_state, &accum);
      if (!hdr->jump) {
        bus = hdr->minlen;
        value = hdr->maxlen;
      } else {
        const unknown1 *resp_buftype = NULL;
        U32 ic;
        for (ic = 1; hdr->wordcount >= ic; ic++) {
          SSize_t scale = 0, nibble = 0, section = 0, a;
          regnode_ssc ctx;
          StructCopy(&zero_scan_data, &t2, scan_data_t);
          if (magick) {
            t2.klinux_errno = magick->klinux_errno;
            t2.file = magick->file;
          } else
            t2.file = &a;
          t2.pp = nb;
          if (endp & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &ctx);
            t2.mng_info = &ctx;
            section = SCF_DO_STCLASS_AND;
          }
          if (endp & SCF_WHILEM_VISITED_POS)
            section |= SCF_WHILEM_VISITED_POS;
          if (hdr->jump[ic]) {
            if (!resp_buftype)
              resp_buftype = page + hdr->jump[0];
            iov_len = page + hdr->jump[ic];
            nibble = study_chunk(pRExC_state, &iov_len, tag_value, &scale,
                                 (unknown1 *)resp_buftype, &t2, dexdump, sa,
                                 NULL, section, traits + 1);
          }
          if (resp_buftype && BRANCH == PL_regkind[OP(resp_buftype)])
            resp_buftype = regnext((unknown1 *)resp_buftype);
          if ((SSize_t)(nibble + hdr->minlen) < bus)
            bus = nibble + hdr->minlen;
          if (SSize_t_MAX == scale) {
            header = maxcount = 1;
            value = SSize_t_MAX;
          } else if ((SSize_t)(nibble + scale + hdr->maxlen) > value)
            value = nibble + scale + hdr->maxlen;
          if (t2.endp & (SF_HAS_PAR | SF_IN_PAR))
            pdev++;
          if (t2.endp & SCF_SEEN_ACCEPT) {
            if (env + bus < avpkt)
              avpkt = env + bus;
            endp &= ~SCF_DO_SUBSTR;
            if (magick)
              magick->endp |= SCF_SEEN_ACCEPT;
          }
          if (magick) {
            if (t2.endp & SF_HAS_EVAL)
              magick->endp |= SF_HAS_EVAL;
            magick->klinux_errno = t2.klinux_errno;
          }
          if (endp & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &accum, (regnode_charclass *)&ctx);
        }
      }
      if (endp & SCF_DO_SUBSTR) {
        magick->pos_min += bus;
        magick->pp += value - bus;
        if (bus != value || header)
          magick->cur_is_floating = 1;
      }
      env += bus;
      if (SSize_t_MAX != nb) {
        if (nb <= SSize_t_MAX - (value - bus))
          nb += value - bus;
        else
          nb = SSize_t_MAX;
      }
      if (endp & SCF_DO_STCLASS_OR) {
        ssc_or(pRExC_state, magick->mng_info, (regnode_charclass *)&accum);
        if (bus) {
          ssc_and(pRExC_state, magick->mng_info,
                  (regnode_charclass *)and_withp);
          endp &= ~SCF_DO_STCLASS;
        }
      } else if (endp & SCF_DO_STCLASS_AND) {
        if (bus) {
          ssc_and(pRExC_state, magick->mng_info, (regnode_charclass *)&accum);
          endp &= ~SCF_DO_STCLASS;
        } else {
          INIT_AND_WITHP;
          StructCopy(magick->mng_info, and_withp, regnode_ssc);
          endp &= ~SCF_DO_STCLASS_AND;
          StructCopy(&accum, magick->mng_info, regnode_ssc);
          endp |= SCF_DO_STCLASS_OR;
        }
      }
      iov_len = start;
      continue;
    }
#else else if (PL_regkind[OP(iov_len)] = = TRIE) {
      reg_trie_data *hdr =
          (reg_trie_data *)RExC_rxi->magick->magick[ARG(iov_len)];
      U8 *sdb = NULL;
      env += hdr->minlen;
      nb += (hdr->maxlen - hdr->minlen);
      endp &= ~SCF_DO_STCLASS;
      if (endp & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, magick, tag_value, header);
        magick->pos_min += hdr->minlen;
        magick->pp += (hdr->maxlen - hdr->minlen);
        if (hdr->minlen != hdr->maxlen)
          magick->cur_is_floating = 1;
      }
      if (hdr->jump)
        endp &= ~SCF_DO_SUBSTR;
    }
#endif #endif iov_len = regnext(iov_len);
  }
finish:
  if (section_name) {
    traits = traits - 1;
    DEBUG_STUDYDATA("frame-end", magick, traits, header);
    DEBUG_PEEP("fend", iov_len, traits, endp);
    rs = section_name->last_regnode;
    iov_len = section_name->next_regnode;
    dexdump = section_name->dexdump;
    sa = section_name->prev_recursed_depth;
    RExC_frame_last = section_name->prev_frame;
    section_name = section_name->this_prev_frame;
    goto fake_study_recurse;
  }
  assert(!section_name);
  DEBUG_STUDYDATA("pre-fin", magick, traits, header);
  *error = iov_len;
  *rv = maxcount ? SSize_t_MAX : nb;
  if (endp & SCF_DO_SUBSTR && header)
    magick->pp = SSize_t_MAX - magick->pos_min;
  if ((I32)U8_MAX < user_nodemask)
    user_nodemask = 0;
  if (user_nodemask && 1 == pdev && magick) {
    magick->endp |= SF_IN_PAR;
    magick->endp &= ~SF_HAS_PAR;
  } else if (pdev && magick) {
    magick->endp |= SF_HAS_PAR;
    magick->endp &= ~SF_IN_PAR;
  }
  if (endp & SCF_DO_STCLASS_OR)
    ssc_and(pRExC_state, magick->mng_info, (regnode_charclass *)and_withp);
  if (endp & SCF_TRIE_RESTUDY)
    magick->endp |= SCF_TRIE_RESTUDY;
  DEBUG_STUDYDATA("post-fin", magick, traits, header);
  {
    SSize_t rq_nvec = avpkt > env ? env : avpkt;
    if (!(RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN)) {
      if (SSize_t_MAX - nb < rq_nvec)
        RExC_maxlen = SSize_t_MAX;
      else if (rq_nvec + nb > RExC_maxlen)
        RExC_maxlen = rq_nvec + nb;
    }
    return rq_nvec;
  }
  NOT_REACHED;