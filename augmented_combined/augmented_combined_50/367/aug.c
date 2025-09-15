STATIC SSize_t S_study_chunk(pTHX_ RExC_state_t *pRExC_state, packets **scanp,
                             SSize_t *config, SSize_t *deltap, packets *insn,
                             scan_data_t *data, I32 avail_in, U32 height,
                             regnode_ssc *and_withp, U32 flags, U32 depth) {
  dVAR;
  SSize_t total_len = 0;
  I32 pirlvl = 0, code;
  packets *x1 = *scanp, *pdev;
  SSize_t delta = 0;
  int is_inf = (flags & SCF_DO_SUBSTR) && (data->flags & SF_IS_INF);
  int is_inf_internal = 0;
  I32 is_par = OPEN == OP(x1) ? ARG(x1) : 0;
  scan_data_t iov;
  SV *unknown5 = NULL;
  packets *first_non_open = x1;
  SSize_t str_start = SSize_t_MAX;
  scan_frame *cmd = NULL;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_STUDY_CHUNK;
  RExC_study_started = 1;
  Zero(&iov, 1, scan_data_t);
  if (depth == 0) {
    for (; first_non_open && OPEN == OP(first_non_open);) {
      first_non_open = regnext(first_non_open);
    }
  }
fake_study_recurse:
  DEBUG_r(RExC_study_chunk_recursed_count++;);
  DEBUG_OPTIMISE_MORE_r({
    Perl_re_indentf(
        aTHX_ "study_chunk stopparen=%ld recursed_count=%lu depth=%lu "
              "recursed_depth=%lu scan=%p last=%p",
        depth, (long)avail_in, (unsigned long)RExC_study_chunk_recursed_count,
        (unsigned long)depth, (unsigned long)height, x1, insn);
    if (height) {
      U32 addr;
      U32 j;
      j = 0;
      while (height > j) {
        for (addr = 0; (U32)RExC_total_parens > addr; addr++) {
          if (PAREN_TEST(RExC_study_chunk_recursed +
                             (j * RExC_study_chunk_recursed_bytes),
                         addr) &&
              (!j ||
               !PAREN_TEST(RExC_study_chunk_recursed +
                               ((j - 1) * RExC_study_chunk_recursed_bytes),
                           addr))) {
            Perl_re_printf(aTHX_ " %d", (int)addr);
            break;
          }
        }
        if (height > j + 1) {
          Perl_re_printf(aTHX_ ",");
        }
        j++;
      }
    }
    Perl_re_printf(aTHX_ "\n");
  });
  for (; x1 && END != OP(x1) && insn > x1;) {
    UV next_image = 0;
    bool unfolded_multi_char = FALSE;
    DEBUG_STUDYDATA("Peep", data, depth, is_inf);
    DEBUG_PEEP("Peep", x1, depth, flags);
    JOIN_EXACT(x1, &next_image, &unfolded_multi_char, 0);
    if (CURLYX != OP(x1)) {
      const int max =
          (reg_off_by_arg[OP(x1)] ? I32_MAX
                                  : (U16_MAX > I32_MAX ? I32_MAX : U16_MAX));
      int section_name = (reg_off_by_arg[OP(x1)] ? ARG(x1) : NEXT_OFF(x1));
      int noff;
      packets *n = x1;
      while ((n = regnext(n)) &&
             ((NOTHING == PL_regkind[OP(n)] && (noff = NEXT_OFF(n))) ||
              ((LONGJMP == OP(n)) && (noff = ARG(n)))) &&
             max > section_name + noff)
        section_name += noff;
      if (reg_off_by_arg[OP(x1)])
        ARG(x1) = section_name;
      else
        NEXT_OFF(x1) = section_name;
    }
    if (DEFINEP != OP(x1))
      if (BRANCH == OP(x1) || BRANCHJ == OP(x1) || IFTHEN == OP(x1)) {
        pdev = regnext(x1);
        code = OP(x1);
        if (code == OP(pdev) || IFTHEN == code) {
          SSize_t buf = 0, subtype = SSize_t_MAX, max_value = 0;
          regnode_ssc h;
          packets *const startbranch = x1;
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, config, is_inf);
          }
          if (flags & SCF_DO_STCLASS)
            ssc_init_zero(pRExC_state, &h);
          while (code == OP(x1)) {
            SSize_t ts, rv, isum;
            I32 stack = 0;
            regnode_ssc this_class;
            DEBUG_PEEP("Branch", x1, depth, flags);
            max_value++;
            StructCopy(&zero_scan_data, &iov, scan_data_t);
            if (data) {
              iov.whilem_c = data->whilem_c;
              iov.s_len = data->s_len;
            } else
              iov.s_len = &isum;
            iov.clone_info = delta;
            pdev = regnext(x1);
            x1 = NEXTOPER(x1);
            if (BRANCH != code)
              x1 = NEXTOPER(x1);
            if (flags & SCF_DO_STCLASS) {
              ssc_init(pRExC_state, &this_class);
              iov.sdb_verdef = &this_class;
              stack = SCF_DO_STCLASS_AND;
            }
            if (flags & SCF_WHILEM_VISITED_POS)
              stack |= SCF_WHILEM_VISITED_POS;
            rv = study_chunk(pRExC_state, &x1, config, &ts, pdev, &iov,
                             avail_in, height, NULL, stack, depth + 1);
            if (rv < subtype)
              subtype = rv;
            if (SSize_t_MAX == ts) {
              is_inf = is_inf_internal = 1;
              buf = SSize_t_MAX;
            } else if (rv + ts > buf)
              buf = rv + ts;
            x1 = pdev;
            if (iov.flags & (SF_HAS_PAR | SF_IN_PAR))
              pirlvl++;
            if (iov.flags & SCF_SEEN_ACCEPT) {
              if (rv < str_start)
                str_start = total_len + subtype;
              flags &= ~SCF_DO_SUBSTR;
              if (data)
                data->flags |= SCF_SEEN_ACCEPT;
            }
            if (data) {
              if (iov.flags & SF_HAS_EVAL)
                data->flags |= SF_HAS_EVAL;
              data->whilem_c = iov.whilem_c;
            }
            if (flags & SCF_DO_STCLASS)
              ssc_or(pRExC_state, &h, (regnode_charclass *)&this_class);
          }
          if (IFTHEN == code && 2 > max_value)
            subtype = 0;
          if (flags & SCF_DO_SUBSTR) {
            data->pos_min += subtype;
            if (SSize_t_MAX - (buf - subtype) <= data->clone_info)
              data->clone_info = SSize_t_MAX;
            else
              data->clone_info += buf - subtype;
            if (subtype != buf || is_inf)
              data->cur_is_floating = 1;
          }
          total_len += subtype;
          if (SSize_t_MAX == delta || 0 > SSize_t_MAX - delta - (buf - subtype))
            delta = SSize_t_MAX;
          else
            delta += buf - subtype;
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, data->sdb_verdef, (regnode_charclass *)&h);
            if (subtype) {
              ssc_and(pRExC_state, data->sdb_verdef,
                      (regnode_charclass *)and_withp);
              flags &= ~SCF_DO_STCLASS;
            }
          } else if (flags & SCF_DO_STCLASS_AND) {
            if (subtype) {
              ssc_and(pRExC_state, data->sdb_verdef, (regnode_charclass *)&h);
              flags &= ~SCF_DO_STCLASS;
            } else {
              INIT_AND_WITHP;
              StructCopy(data->sdb_verdef, and_withp, regnode_ssc);
              flags &= ~SCF_DO_STCLASS_AND;
              StructCopy(&h, data->sdb_verdef, regnode_ssc);
              flags |= SCF_DO_STCLASS_OR;
            }
          }
          if (PERL_ENABLE_TRIE_OPTIMISATION && BRANCH == OP(startbranch)) {
            int made = 0;
            if (!unknown5) {
              unknown5 = get_sv(RE_TRIE_MAXBUF_NAME, 1);
              if (!SvIOK(unknown5))
                sv_setiv(unknown5, RE_TRIE_MAXBUF_INIT);
            }
            if (0 <= SvIV(unknown5)) {
              packets *pc;
              packets *first = (packets *)NULL;
              packets *insn = (packets *)NULL;
              packets *bus = x1;
              U8 trietype = 0;
              U32 methods = 0;
              while (TAIL == OP(bus)) {
                bus = regnext(bus);
              }
              DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, bus, NULL, pRExC_state);
                Perl_re_indentf(
                    aTHX_ "%s %" UVuf ":%s\n", depth + 1,
                    "Looking for TRIE'able sequences. Tail node is ",
                    (UV)REGNODE_OFFSET(bus), SvPV_nolen_const(RExC_mysv));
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
                      : 0) for (pc = startbranch; x1 != pc; pc = regnext(pc)) {
                packets *const fmt = NEXTOPER(pc);
                U8 noper_type = OP(fmt);
                U8 noper_trietype = TRIE_TYPE(noper_type);
#if defined(DEBUGGING) ||
                    defined(NOJUMPTRIE)
                        packets *const noper_next = regnext(fmt);
                U8 noper_next_type =
                    (noper_next && noper_next < bus) ? OP(noper_next) : 0;
                U8 noper_next_trietype = (noper_next && noper_next < bus)
                                             ? TRIE_TYPE(noper_next_type)
                                             : 0;
#endif DEBUG_TRIE_COMPILE_r({
                  regprop(RExC_rx, RExC_mysv, pc, NULL, pRExC_state);
                  Perl_re_indentf(aTHX_ "- %d:%s (%d)", depth + 1,
                                  REG_NODE_NUM(pc), SvPV_nolen_const(RExC_mysv),
                                  REG_NODE_NUM(pc));
                  regprop(RExC_rx, RExC_mysv, fmt, NULL, pRExC_state);
                  Perl_re_printf(aTHX_ " -> %d:%s", REG_NODE_NUM(fmt),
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
                      REG_NODE_NUM(first), REG_NODE_NUM(insn), REG_NODE_NUM(pc),
                      PL_reg_name[trietype], PL_reg_name[noper_trietype],
                      PL_reg_name[noper_next_trietype]);
                });
                if (noper_trietype &&
                    ((noper_trietype == NOTHING) || (trietype == NOTHING) ||
                     (trietype == noper_trietype)) #ifdef NOJUMPTRIE &&
                    bus <= noper_next #endif && U16_MAX > methods) {
                  if (!first) {
                    first = pc;
                    if (noper_trietype == NOTHING) {
#if !defined(DEBUGGING) && !defined(NOJUMPTRIE)
                                                     packets *const noper_next =
                          regnext(fmt);
                      U8 noper_next_type =
                          (noper_next && noper_next < bus) ? OP(noper_next) : 0;
                      U8 noper_next_trietype =
                          noper_next_type ? TRIE_TYPE(noper_next_type) : 0;
#endif if (noper_next_trietype) {
                        trietype = noper_next_trietype;
                      }
                      else if (noper_next_type) {
                        first = NULL;
                      }
                    } else {
                      trietype = noper_trietype;
                    }
                  } else {
                    if (trietype == NOTHING)
                      trietype = noper_trietype;
                    insn = pc;
                  }
                  if (first)
                    methods++;
                } else {
                  if (insn) {
                    if (trietype && trietype != NOTHING)
                      make_trie(pRExC_state, startbranch, first, pc, bus,
                                methods, trietype, depth + 1);
                    insn = NULL;
                  }
                  if (noper_trietype #ifdef NOJUMPTRIE &&
                      noper_next >= bus #endif) {
                    methods = 1;
                    first = pc;
                    trietype = noper_trietype;
                  } else if (first) {
                    methods = 0;
                    first = NULL;
                    trietype = 0;
                  }
                }
              }
              DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, pc, NULL, pRExC_state);
                Perl_re_indentf(aTHX_ "- %s (%d) <SCAN FINISHED> ", depth + 1,
                                SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(pc));
                Perl_re_printf(aTHX_ "(First==%d, Last==%d, Cur==%d, tt==%s)\n",
                               REG_NODE_NUM(first), REG_NODE_NUM(insn),
                               REG_NODE_NUM(pc), PL_reg_name[trietype]);
              });
              if (insn && trietype) {
                if (NOTHING != trietype) {
                  made = make_trie(pRExC_state, startbranch, first, x1, bus,
                                   methods, trietype, depth + 1);
#ifdef TRIE_STUDY_OPT if (((made == MADE_EXACT_TRIE &&
                                              startbranch == first) ||
                                             (first_non_open == first)) &&
                                            depth == 0) {
                    flags |= SCF_TRIE_RESTUDY;
                    if (startbranch == first && x1 >= bus) {
                      RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
                    }
                  }
#endif
                } else {
                  if (startbranch == first) {
                    packets *opt;
                    DEBUG_TRIE_COMPILE_r({
                      regprop(RExC_rx, RExC_mysv, pc, NULL, pRExC_state);
                      Perl_re_indentf(aTHX_
                                      "- %s (%d) <NOTHING BRANCH SEQUENCE>\n",
                                      depth + 1, SvPV_nolen_const(RExC_mysv),
                                      REG_NODE_NUM(pc));
                    });
                    OP(startbranch) = NOTHING;
                    NEXT_OFF(startbranch) = bus - startbranch;
                    for (opt = startbranch + 1; opt < bus; opt++)
                      OP(opt) = OPTIMIZED;
                  }
                }
              }
            }
          } else {
            SSize_t minlen = 0;
            SSize_t ts = 0;
            SSize_t fake_last_close = 0;
            I32 stack = SCF_IN_DEFINE;
            StructCopy(&zero_scan_data, &iov, scan_data_t);
            x1 = regnext(x1);
            assert(IFTHEN == OP(x1));
            DEBUG_PEEP("expect IFTHEN", x1, depth, flags);
            iov.s_len = &fake_last_close;
            minlen = *config;
            pdev = regnext(x1);
            x1 = NEXTOPER(NEXTOPER(x1));
            DEBUG_PEEP("scan", x1, depth, flags);
            DEBUG_PEEP("next", pdev, depth, flags);
            (void)study_chunk(pRExC_state, &x1, &minlen, &ts, pdev, &iov,
                              avail_in, height, NULL, stack, depth + 1);
            x1 = pdev;
          }
        } else if (BRANCHJ == code) {
          x1 = NEXTOPER(NEXTOPER(x1));
        } else
          x1 = NEXTOPER(x1);
        continue;
      } else if (SUSPEND == OP(x1) || GOSUB == OP(x1)) {
        I32 prefix = 0;
        packets *mr = NULL;
        packets *attr = NULL;
        U32 my_recursed_depth = height;
        if (OP(x1) != SUSPEND) {
          prefix = ARG(x1);
          RExC_recurse[ARG2L(x1)] = x1;
          mr = REGNODE_p(RExC_open_parens[prefix]);
          attr = REGNODE_p(RExC_close_parens[prefix]);
          if ((flags & SCF_IN_DEFINE) ||
              ((is_inf_internal || is_inf ||
                (data && data->flags & SF_IS_INF)) &&
               (0 == (flags & (SCF_DO_STCLASS | SCF_DO_SUBSTR))))) {
            x1 = regnext(x1);
            continue;
          }
          if (!height ||
              !PAREN_TEST(RExC_study_chunk_recursed +
                              ((height - 1) * RExC_study_chunk_recursed_bytes),
                          prefix)) {
            if (!height) {
              Zero(RExC_study_chunk_recursed, RExC_study_chunk_recursed_bytes,
                   U8);
            } else {
              Copy(RExC_study_chunk_recursed +
                       ((height - 1) * RExC_study_chunk_recursed_bytes),
                   RExC_study_chunk_recursed +
                       (height * RExC_study_chunk_recursed_bytes),
                   RExC_study_chunk_recursed_bytes, U8);
            }
            DEBUG_STUDYDATA("gosub-set", data, depth, is_inf);
            PAREN_SET(RExC_study_chunk_recursed +
                          (height * RExC_study_chunk_recursed_bytes),
                      prefix);
            my_recursed_depth = height + 1;
          } else {
            DEBUG_STUDYDATA("gosub-inf", data, depth, is_inf);
            if (flags & SCF_DO_SUBSTR) {
              scan_commit(pRExC_state, data, config, is_inf);
              data->cur_is_floating = 1;
            }
            is_inf = is_inf_internal = 1;
            if (flags & SCF_DO_STCLASS_OR)
              ssc_anything(data->sdb_verdef);
            flags &= ~SCF_DO_STCLASS;
            mr = NULL;
          }
        } else {
          prefix = avail_in;
          mr = x1 + 2;
          attr = regnext(x1);
        }
        if (mr) {
          scan_frame *maxcount;
          assert(attr);
          if (!RExC_frame_last) {
            Newxz(maxcount, 1, scan_frame);
            SAVEDESTRUCTOR_X(S_unwind_scan_frames, maxcount);
            RExC_frame_head = maxcount;
            RExC_frame_count++;
          } else if (!RExC_frame_last->next_frame) {
            Newxz(maxcount, 1, scan_frame);
            RExC_frame_last->next_frame = maxcount;
            maxcount->prev_frame = RExC_frame_last;
            RExC_frame_count++;
          } else {
            maxcount = RExC_frame_last->next_frame;
          }
          RExC_frame_last = maxcount;
          maxcount->next_regnode = regnext(x1);
          maxcount->last_regnode = insn;
          maxcount->avail_in = avail_in;
          maxcount->prev_recursed_depth = height;
          maxcount->this_prev_frame = cmd;
          DEBUG_STUDYDATA("frame-new", data, depth, is_inf);
          DEBUG_PEEP("fnew", x1, depth, flags);
          cmd = maxcount;
          x1 = mr;
          avail_in = prefix;
          insn = attr;
          depth = depth + 1;
          height = my_recursed_depth;
          continue;
        }
      } else if (EXACT == OP(x1) || EXACT_ONLY8 == OP(x1) || EXACTL == OP(x1)) {
        SSize_t l = STR_LEN(x1);
        UV uc;
        assert(l);
        if (UTF) {
          const U8 *const out = (U8 *)STRING(x1);
          uc = utf8_to_uvchr_buf(out, out + l, NULL);
          l = utf8_length(out, out + l);
        } else {
          uc = *((U8 *)STRING(x1));
        }
        total_len += l;
        if (flags & SCF_DO_SUBSTR) {
          if (-1 == data->last_end) {
            data->last_start_min = data->pos_min;
            data->last_start_max =
                is_inf ? SSize_t_MAX : data->pos_min + data->clone_info;
          }
          sv_catpvn(data->sdb_parent, STRING(x1), STR_LEN(x1));
          if (UTF)
            SvUTF8_on(data->sdb_parent);
          {
            SV *const runes = data->sdb_parent;
            MAGIC *const port = SvUTF8(runes) && SvMAGICAL(runes)
                                    ? mg_find(runes, PERL_MAGIC_utf8)
                                    : NULL;
            if (port && 0 <= port->mg_len)
              port->mg_len +=
                  utf8_length((U8 *)STRING(x1), (U8 *)STRING(x1) + STR_LEN(x1));
          }
          data->last_end = data->pos_min + l;
          data->pos_min += l;
          data->flags &= ~SF_BEFORE_EOL;
        }
        if (flags & SCF_DO_STCLASS_AND) {
          ssc_cp_and(data->sdb_verdef, uc);
          ANYOF_FLAGS(data->sdb_verdef) &= ~SSC_MATCHES_EMPTY_STRING;
          ssc_clear_locale(data->sdb_verdef);
        } else if (flags & SCF_DO_STCLASS_OR) {
          ssc_add_cp(data->sdb_verdef, uc);
          ssc_and(pRExC_state, data->sdb_verdef,
                  (regnode_charclass *)and_withp);
          ANYOF_FLAGS(data->sdb_verdef) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        flags &= ~SCF_DO_STCLASS;
      } else if (PL_regkind[OP(x1)] = = EXACT) {
        SSize_t l = STR_LEN(x1);
        const U8 *out = (U8 *)STRING(x1);
        if (flags & SCF_DO_SUBSTR) {
          assert(data);
          scan_commit(pRExC_state, data, config, is_inf);
        }
        if (UTF) {
          l = utf8_length(out, out + l);
        }
        if (unfolded_multi_char) {
          RExC_seen |= REG_UNFOLDED_MULTI_SEEN;
        }
        total_len += l - next_image;
        assert(0 <= total_len);
        delta += next_image;
        if (flags & SCF_DO_SUBSTR) {
          data->pos_min += l - next_image;
          if (0 > data->pos_min) {
            data->pos_min = 0;
          }
          data->clone_info += next_image;
          if (next_image) {
            data->cur_is_floating = 1;
          }
        }
        if (flags & SCF_DO_STCLASS) {
          SV *EXACTF_invlist = _make_exactf_invlist(pRExC_state, x1);
          assert(EXACTF_invlist);
          if (flags & SCF_DO_STCLASS_AND) {
            if (OP(x1) != EXACTFL)
              ssc_clear_locale(data->sdb_verdef);
            ANYOF_FLAGS(data->sdb_verdef) &= ~SSC_MATCHES_EMPTY_STRING;
            ANYOF_POSIXL_ZERO(data->sdb_verdef);
            ssc_intersection(data->sdb_verdef, EXACTF_invlist, FALSE);
          } else {
            ssc_union(data->sdb_verdef, EXACTF_invlist, FALSE);
            ssc_and(pRExC_state, data->sdb_verdef,
                    (regnode_charclass *)and_withp);
            ANYOF_FLAGS(data->sdb_verdef) &= ~SSC_MATCHES_EMPTY_STRING;
          }
          flags &= ~SCF_DO_STCLASS;
          SvREFCNT_dec(EXACTF_invlist);
        }
      } else if (REGNODE_VARIES(OP(x1))) {
        SSize_t mincount, errno, rv, ts, pos_before = 0;
        I32 fl = 0, stack = flags;
        packets *const oscan = x1;
        regnode_ssc this_class;
        regnode_ssc *scanline = NULL;
        I32 suffix_len = 0;
        switch (PL_regkind[OP(x1)]) {
        case WHILEM:
          x1 = NEXTOPER(x1);
          goto finish;
        case PLUS:
          if (flags & (SCF_DO_SUBSTR | SCF_DO_STCLASS)) {
            pdev = NEXTOPER(x1);
            if (OP(pdev) == EXACT || OP(pdev) == EXACT_ONLY8 ||
                OP(pdev) == EXACTL || (flags & SCF_DO_STCLASS)) {
              mincount = 1;
              errno = REG_INFTY;
              pdev = regnext(x1);
              x1 = NEXTOPER(x1);
              goto do_curly;
            }
          }
          if (flags & SCF_DO_SUBSTR)
            data->pos_min++;
          total_len++;
        case STAR:
          pdev = NEXTOPER(x1);
          if (OP(pdev) == EXACTFU_S_EDGE) {
            OP(pdev) = EXACTFU;
          }
          if (STR_LEN(pdev) == 1 && isALPHA_A(*STRING(pdev)) &&
              (OP(pdev) == EXACTFAA ||
               (OP(pdev) == EXACTFU &&
                !HAS_NONLATIN1_SIMPLE_FOLD_CLOSURE(*STRING(pdev))))) {
            U8 mask = ~('   A ' ^ '   a ');
            assert(isALPHA_A(*STRING(pdev)));
            OP(pdev) = ANYOFM;
            ARG_SET(pdev, *STRING(pdev) & mask);
            FLAGS(pdev) = mask;
          }
          if (flags & SCF_DO_STCLASS) {
            mincount = 0;
            errno = REG_INFTY;
            pdev = regnext(x1);
            x1 = NEXTOPER(x1);
            goto do_curly;
          }
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, config, is_inf);
            data->cur_is_floating = 1;
          }
          is_inf = is_inf_internal = 1;
          x1 = regnext(x1);
          goto optimize_curly_tail;
        case CURLY:
          if (avail_in > 0 && (OP(x1) == CURLYN || OP(x1) == CURLYM) &&
              (x1->flags == avail_in)) {
            mincount = 1;
            errno = 1;
          } else {
            mincount = ARG1(x1);
            errno = ARG2(x1);
          }
          pdev = regnext(x1);
          if (OP(x1) == CURLYX) {
            I32 lp = (data ? *(data->s_len) : 0);
            x1->flags = ((lp <= (I32)U8_MAX) ? (U8)lp : U8_MAX);
          }
          x1 = NEXTOPER(x1) + EXTRA_STEP_2ARGS;
          suffix_len = (OP(x1) == EVAL);
        do_curly:
          if (flags & SCF_DO_SUBSTR) {
            if (mincount == 0)
              scan_commit(pRExC_state, data, config, is_inf);
            pos_before = data->pos_min;
          }
          if (data) {
            fl = data->flags;
            data->flags &= ~(SF_HAS_PAR | SF_IN_PAR | SF_HAS_EVAL);
            if (is_inf)
              data->flags |= SF_IS_INF;
          }
          if (flags & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &this_class);
            scanline = data->sdb_verdef;
            data->sdb_verdef = &this_class;
            stack |= SCF_DO_STCLASS_AND;
            stack &= ~SCF_DO_STCLASS_OR;
          }
          if ((mincount > 1) || (errno > 1 && errno != REG_INFTY))
            stack &= ~SCF_WHILEM_VISITED_POS;
          rv = study_chunk(
              pRExC_state, &x1, config, &ts, insn, data, avail_in, height, NULL,
              (mincount == 0 ? (stack & ~SCF_DO_SUBSTR) : stack), depth + 1);
          if (flags & SCF_DO_STCLASS)
            data->sdb_verdef = scanline;
          if (mincount == 0 || rv == 0) {
            if (flags & SCF_DO_STCLASS_OR) {
              ssc_or(pRExC_state, data->sdb_verdef,
                     (regnode_charclass *)&this_class);
            } else if (flags & SCF_DO_STCLASS_AND) {
              INIT_AND_WITHP;
              StructCopy(data->sdb_verdef, and_withp, regnode_ssc);
              flags &= ~SCF_DO_STCLASS_AND;
              StructCopy(&this_class, data->sdb_verdef, regnode_ssc);
              flags |= SCF_DO_STCLASS_OR;
              ANYOF_FLAGS(data->sdb_verdef) |= SSC_MATCHES_EMPTY_STRING;
            }
          } else {
            if (flags & SCF_DO_STCLASS_OR) {
              ssc_or(pRExC_state, data->sdb_verdef,
                     (regnode_charclass *)&this_class);
              ssc_and(pRExC_state, data->sdb_verdef,
                      (regnode_charclass *)and_withp);
            } else if (flags & SCF_DO_STCLASS_AND)
              ssc_and(pRExC_state, data->sdb_verdef,
                      (regnode_charclass *)&this_class);
            flags &= ~SCF_DO_STCLASS;
          }
          if (!x1)
            x1 = pdev;
          if (((flags & (SCF_TRIE_DOING_RESTUDY | SCF_DO_SUBSTR)) ==
               SCF_DO_SUBSTR) &&
              (suffix_len || !(mincount == 0 && errno == 1)) && (rv == 0) &&
              (ts == 0) && data && !(data->flags & (SF_HAS_PAR | SF_IN_PAR)) &&
              errno <= REG_INFTY / 3) {
            _WARN_HELPER(RExC_precomp_end, packWARN(WARN_REGEXP),
                         Perl_ck_warner(
                             aTHX_ packWARN(WARN_REGEXP),
                             "Quantifier unexpected on zero-length expression "
                             "in regex m/%" UTF8f "/",
                             UTF8fARG(UTF, RExC_precomp_end - RExC_precomp,
                                      RExC_precomp)));
          }
          total_len += rv * mincount;
          is_inf_internal |=
              ts == SSize_t_MAX || (errno == REG_INFTY && rv + ts > 0);
          is_inf |= is_inf_internal;
          if (is_inf) {
            delta = SSize_t_MAX;
          } else {
            delta += (rv + ts) * errno - rv * mincount;
          }
          if (OP(oscan) == CURLYX && data && data->flags & SF_IN_PAR &&
              !(data->flags & SF_HAS_EVAL) && !ts && rv == 1) {
            packets *bits = NEXTOPER(oscan) + EXTRA_STEP_2ARGS;
            packets *const nxt1 = bits;
#ifdef DEBUGGING packets *nxt2;
#endif bits = regnext(bits);
            if (!REGNODE_SIMPLE(OP(bits)) &&
                !(PL_regkind[OP(bits)] == EXACT && STR_LEN(bits) == 1))
              goto nogo;
#ifdef DEBUGGING nxt2 = bits;
#endif bits = regnext(bits);
            if (OP(bits) != CLOSE)
              goto nogo;
            if (RExC_open_parens) {
              RExC_open_parens[ARG(nxt1)] = REGNODE_OFFSET(oscan);
              RExC_close_parens[ARG(nxt1)] = REGNODE_OFFSET(bits) + 2;
            }
            oscan->flags = (U8)ARG(bits);
            OP(oscan) = CURLYN;
            OP(nxt1) = NOTHING;
#ifdef DEBUGGING OP(nxt1 + 1) = OPTIMIZED;
            NEXT_OFF(nxt1 + 1) = 0;
            NEXT_OFF(nxt2) = 0;
            OP(bits) = OPTIMIZED;
            OP(bits + 1) = OPTIMIZED;
            NEXT_OFF(bits + 1) = 0;
#endif
          }
        nogo:
          if (OP(oscan) == CURLYX && data && !(data->flags & SF_HAS_PAR) &&
              !(data->flags & SF_HAS_EVAL) && !ts && rv != 0 &&
              !(RExC_seen & REG_UNFOLDED_MULTI_SEEN)) {
            packets *bits = NEXTOPER(oscan) + EXTRA_STEP_2ARGS;
            packets *nxt2;
            OP(oscan) = CURLYM;
            while ((nxt2 = regnext(bits)) && (OP(nxt2) != WHILEM))
              bits = nxt2;
            OP(nxt2) = SUCCEED;
            if ((data->flags & SF_IN_PAR) && OP(bits) == CLOSE) {
              packets *nxt1 = NEXTOPER(oscan) + EXTRA_STEP_2ARGS;
              oscan->flags = (U8)ARG(bits);
              if (RExC_open_parens) {
                RExC_open_parens[ARG(nxt1)] = REGNODE_OFFSET(oscan);
                RExC_close_parens[ARG(nxt1)] = REGNODE_OFFSET(nxt2) + 1;
              }
              OP(nxt1) = OPTIMIZED;
              OP(bits) = OPTIMIZED;
#ifdef DEBUGGING OP(nxt1 + 1) = OPTIMIZED;
              OP(bits + 1) = OPTIMIZED;
              NEXT_OFF(nxt1 + 1) = 0;
              NEXT_OFF(bits + 1) = 0;
#endif #if 0 while (nxt1 && (OP(nxt1) != WHILEM)) {
                packets *name = regnext(nxt1);
                if (name == bits) {
                  if (reg_off_by_arg[OP(nxt1)])
                    ARG_SET(nxt1, nxt2 - nxt1);
                  else if (nxt2 - nxt1 < U16_MAX)
                    NEXT_OFF(nxt1) = nxt2 - nxt1;
                  else
                    OP(bits) = NOTHING;
                }
                nxt1 = name;
              }
#endif study_chunk(pRExC_state, &nxt1, config, &ts, bits, NULL,
                                 avail_in, height, NULL, 0, depth + 1);
            } else
              oscan - > flags = 0;
          } else if ((OP(oscan) == CURLYX) &&
                     (flags & SCF_WHILEM_VISITED_POS) && (errno == REG_INFTY) &&
                     data) {
            packets *bits = oscan + NEXT_OFF(oscan);
            if (OP(PREVOPER(bits)) == NOTHING)
              bits += ARG(bits);
            bits = PREVOPER(bits);
            if (bits->flags & 0xf) {
            } else if (++data->whilem_c < 16) {
              assert(data->whilem_c <= RExC_whilem_seen);
              bits->flags = (U8)(data->whilem_c | (RExC_whilem_seen << 4));
            }
          }
          if (data && fl & (SF_HAS_PAR | SF_IN_PAR))
            pirlvl++;
          if (flags & SCF_DO_SUBSTR) {
            SV *ystep = NULL;
            STRLEN last_chrs = 0;
            int indexes = mincount != 0;
            if (data->last_end > 0 && mincount != 0) {
              SSize_t zfree = pos_before >= data->last_start_min
                                  ? pos_before
                                  : data->last_start_min;
              STRLEN l;
              const char *const out = SvPV_const(data->sdb_parent, l);
              SSize_t sock = zfree - data->last_start_min;
              assert(sock >= 0);
              if (UTF)
                sock = utf8_hop_forward((U8 *)out, sock,
                                        (U8 *)SvEND(data->sdb_parent)) -
                       (U8 *)out;
              l -= sock;
              ystep = newSVpvn_utf8(out + sock, l, UTF);
              last_chrs =
                  UTF ? utf8_length((U8 *)(out + sock), (U8 *)(out + sock + l))
                      : l;
              if (ts == 0 && pos_before == zfree) {
                if (mincount > 1) {
                  SvGROW(ystep, (mincount * l) + 1);
                  repeatcpy(SvPVX(ystep) + l, SvPVX_const(ystep), l,
                            mincount - 1);
                  SvCUR_set(ystep, SvCUR(ystep) * mincount);
                  SvCUR_set(data->sdb_parent, SvCUR(data->sdb_parent) - l);
                  sv_catsv(data->sdb_parent, ystep);
                  {
                    SV *runes = data->sdb_parent;
                    MAGIC *port = SvUTF8(runes) && SvMAGICAL(runes)
                                      ? mg_find(runes, PERL_MAGIC_utf8)
                                      : NULL;
                    if (port && port->mg_len >= 0)
                      port->mg_len += last_chrs * (mincount - 1);
                  }
                  last_chrs *= mincount;
                  data->last_end += l * (mincount - 1);
                }
              } else {
                data->last_start_min += rv * (mincount - 1);
                data->last_start_max =
                    is_inf ? SSize_t_MAX
                           : data->last_start_max +
                                 (errno - 1) * (rv + data->clone_info);
              }
            }
            data->pos_min += rv * (mincount - indexes);
#if 0 Perl_re_printf(aTHX_ "counted=%" UVuf " deltanext=%" UVuf
                                       " SSize_t_MAX=%" UVuf " minnext=%" UVuf
                                       " maxcount=%" UVuf " mincount=%" UVuf
                                       "\n",
                                 (UV)indexes, (UV)ts, (UV)SSize_t_MAX, (UV)rv,
                                 (UV)errno, (UV)mincount);
            if (ts != SSize_t_MAX)
              Perl_re_printf(
                  aTHX_ "LHS=%" UVuf " RHS=%" UVuf "\n",
                  (UV)(-indexes * ts + (rv + ts) * errno - rv * mincount),
                  (UV)(SSize_t_MAX - data->clone_info));
#endif if (deltanext == SSize_t_MAX ||
                       -indexes * ts + (rv + ts) * errno - rv * mincount >=
                           SSize_t_MAX - data->clone_info) data->clone_info =
                SSize_t_MAX;
            else data - > clone_info + = -indexes * ts + (rv + ts) * errno -
                                         rv * mincount;
            if (mincount != errno) {
              scan_commit(pRExC_state, data, config, is_inf);
              if (mincount && ystep) {
                SV *const runes = data->sdb_parent;
                MAGIC *const port = SvUTF8(runes) && SvMAGICAL(runes)
                                        ? mg_find(runes, PERL_MAGIC_utf8)
                                        : NULL;
                if (port)
                  port->mg_len = -1;
                sv_setsv(runes, ystep);
                data->last_end = data->pos_min;
                data->last_start_min = data->pos_min - last_chrs;
                data->last_start_max =
                    is_inf ? SSize_t_MAX
                           : data->pos_min + data->clone_info - last_chrs;
              }
              data->cur_is_floating = 1;
            }
            SvREFCNT_dec(ystep);
          }
          if (data && (fl & SF_HAS_EVAL))
            data->flags |= SF_HAS_EVAL;
        optimize_curly_tail:
          if (CURLYX != OP(oscan)) {
            while (PL_regkind[OP(pdev = regnext(oscan))] == NOTHING &&
                   NEXT_OFF(pdev))
              NEXT_OFF(oscan) += NEXT_OFF(pdev);
          }
          continue;
        default:
#ifdef DEBUGGING Perl_croak(
              aTHX_ "panic: unexpected varying REx opcode %d", OP(x1));
#endif case REF:
        case CLUMP:
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, config, is_inf);
            data->cur_is_floating = 1;
          }
          is_inf = is_inf_internal = 1;
          if (flags & SCF_DO_STCLASS_OR) {
            if (OP(x1) == CLUMP) {
              ssc_match_all_cp(data->sdb_verdef);
            } else {
              ssc_anything(data->sdb_verdef);
            }
          }
          flags &= ~SCF_DO_STCLASS;
          break;
        }
      } else if (LNBREAK != OP(x1))
        if (REGNODE_SIMPLE(OP(x1))) {
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, config, is_inf);
            data->pos_min++;
          }
          total_len++;
          if (flags & SCF_DO_STCLASS) {
            bool tid = 0;
            SV *my_invlist = NULL;
            U8 tile;
            ANYOF_FLAGS(data->sdb_verdef) &= ~SSC_MATCHES_EMPTY_STRING;
            switch (OP(x1)) {
            default:
#ifdef DEBUGGING Perl_croak(
                  aTHX_ "panic: unexpected simple REx opcode %d", OP(x1));
#endif case SANY:
              if (flags & SCF_DO_STCLASS_OR)
                ssc_match_all_cp(data->sdb_verdef);
              break;
            case REG_ANY: {
              SV *REG_ANY_invlist = _new_invlist(2);
              REG_ANY_invlist = add_cp_to_invlist(REG_ANY_invlist, '   \ n ');
              if (flags & SCF_DO_STCLASS_OR) {
                ssc_union(data->sdb_verdef, REG_ANY_invlist, TRUE);
              } else if (flags & SCF_DO_STCLASS_AND) {
                ssc_intersection(data->sdb_verdef, REG_ANY_invlist, TRUE);
                ssc_clear_locale(data->sdb_verdef);
              }
              SvREFCNT_dec_NN(REG_ANY_invlist);
            } break;
            case ANYOFD:
            case ANYOFL:
            case ANYOFPOSIXL:
            case ANYOFH:
            case ANYOF:
              if (flags & SCF_DO_STCLASS_AND)
                ssc_and(pRExC_state, data->sdb_verdef, (regnode_charclass *)x1);
              else
                ssc_or(pRExC_state, data->sdb_verdef, (regnode_charclass *)x1);
              break;
            case NANYOFM:
            case ANYOFM: {
              SV *rpy = get_ANYOFM_contents(x1);
              if (flags & SCF_DO_STCLASS_OR) {
                ssc_union(data->sdb_verdef, rpy, tid);
              } else if (flags & SCF_DO_STCLASS_AND) {
                ssc_intersection(data->sdb_verdef, rpy, tid);
              }
              SvREFCNT_dec_NN(rpy);
              break;
            }
            case NPOSIXL:
              tid = 1;
            case POSIXL:
              tile = classnum_to_namedclass(FLAGS(x1)) + tid;
              if (flags & SCF_DO_STCLASS_AND) {
                bool sockfd = cBOOL(ANYOF_POSIXL_TEST(data->sdb_verdef, tile));
                ANYOF_POSIXL_ZERO(data->sdb_verdef);
                if (sockfd) {
                  ANYOF_POSIXL_SET(data->sdb_verdef, tile);
                }
                data->sdb_verdef->invlist = sv_2mortal(_new_invlist(0));
              } else {
                int complement = tile + ((tid) ? -1 : 1);
                assert(flags & SCF_DO_STCLASS_OR);
                if (ANYOF_POSIXL_TEST(data->sdb_verdef, complement)) {
                  ssc_match_all_cp(data->sdb_verdef);
                  ANYOF_POSIXL_CLEAR(data->sdb_verdef, tile);
                  ANYOF_POSIXL_CLEAR(data->sdb_verdef, complement);
                } else {
                  ANYOF_POSIXL_SET(data->sdb_verdef, tile);
                }
              }
              break;
            case NPOSIXA:
              tid = 1;
            case POSIXA:
              my_invlist = invlist_clone(PL_Posix_ptrs[FLAGS(x1)], NULL);
              goto join_posix_and_ascii;
            case NPOSIXD:
            case NPOSIXU:
              tid = 1;
            case POSIXD:
            case POSIXU:
              my_invlist = invlist_clone(PL_XPosix_ptrs[FLAGS(x1)], NULL);
              if (NPOSIXD == OP(x1)) {
                _invlist_subtract(my_invlist, PL_UpperLatin1, &my_invlist);
              }
            join_posix_and_ascii:
              if (flags & SCF_DO_STCLASS_AND) {
                ssc_intersection(data->sdb_verdef, my_invlist, tid);
                ssc_clear_locale(data->sdb_verdef);
              } else {
                assert(flags & SCF_DO_STCLASS_OR);
                ssc_union(data->sdb_verdef, my_invlist, tid);
              }
              SvREFCNT_dec(my_invlist);
            }
            if (flags & SCF_DO_STCLASS_OR)
              ssc_and(pRExC_state, data->sdb_verdef,
                      (regnode_charclass *)and_withp);
            flags &= ~SCF_DO_STCLASS;
          }
        } else if (PL_regkind[OP(x1)] = = EOL && flags & SCF_DO_SUBSTR) {
          data->flags |= (MEOL == OP(x1) ? SF_BEFORE_MEOL : SF_BEFORE_SEOL);
          scan_commit(pRExC_state, data, config, is_inf);
        } else if (BRANCHJ == PL_regkind[OP(x1)] &&
                   (x1 - > flags || data || (flags & SCF_DO_STCLASS)) &&
                   (IFMATCH == OP(x1) || UNLESSM == OP(x1))) {
          if (!PERL_ENABLE_POSITIVE_ASSERTION_STUDY || UNLESSM == OP(x1)) {
            SSize_t ts, rv, isum = 0;
            packets *nscan;
            regnode_ssc verbose;
            int stack = 0;
            StructCopy(&zero_scan_data, &iov, scan_data_t);
            if (data) {
              iov.whilem_c = data->whilem_c;
              iov.s_len = data->s_len;
            } else
              iov.s_len = &isum;
            iov.clone_info = delta;
            if (flags & SCF_DO_STCLASS && !x1->flags && OP(x1) == IFMATCH) {
              ssc_init(pRExC_state, &verbose);
              iov.sdb_verdef = &verbose;
              stack |= SCF_DO_STCLASS_AND;
            }
            if (flags & SCF_WHILEM_VISITED_POS)
              stack |= SCF_WHILEM_VISITED_POS;
            pdev = regnext(x1);
            nscan = NEXTOPER(NEXTOPER(x1));
            rv = study_chunk(pRExC_state, &nscan, config, &ts, insn, &iov,
                             avail_in, height, NULL, stack, depth + 1);
            if (x1->flags) {
              if (0 > ts || (I32)U8_MAX < ts || (I32)U8_MAX < rv ||
                  (I32)U8_MAX < rv + ts) {
                FAIL2("Lookbehind longer than %" UVuf " not implemented",
                      (UV)U8_MAX);
              }
              if (ts) {
                x1->next_off = ts;
                ckWARNexperimental(
                    RExC_parse, WARN_EXPERIMENTAL__VLB,
                    "Variable length lookbehind is experimental");
              }
              x1->flags = (U8)rv + ts;
            }
            if (data) {
              if (iov.flags & (SF_HAS_PAR | SF_IN_PAR))
                pirlvl++;
              if (iov.flags & SF_HAS_EVAL)
                data->flags |= SF_HAS_EVAL;
              data->whilem_c = iov.whilem_c;
            }
            if (stack & SCF_DO_STCLASS_AND) {
              if (flags & SCF_DO_STCLASS_OR) {
                ssc_init(pRExC_state, data->sdb_verdef);
              } else {
                ssc_and(pRExC_state, data->sdb_verdef,
                        (regnode_charclass *)&verbose);
                ANYOF_FLAGS(data->sdb_verdef) |= SSC_MATCHES_EMPTY_STRING;
              }
            }
          }
#if PERL_ENABLE_POSITIVE_ASSERTION_STUDY else {
            SSize_t ts, isum = 0;
            packets *nscan;
            regnode_ssc verbose;
            int stack = 0;
            SSize_t *y;
            Newx(y, 1, SSize_t);
            SAVEFREEPV(y);
            if (data) {
              StructCopy(data, &iov, scan_data_t);
              if ((flags & SCF_DO_SUBSTR) && data->sdb_parent) {
                stack |= SCF_DO_SUBSTR;
                if (x1->flags)
                  scan_commit(pRExC_state, &iov, config, is_inf);
                iov.sdb_parent = newSVsv(data->sdb_parent);
              }
            } else
              iov.s_len = &isum;
            iov.flags = 0;
            iov.substrs[0].flags = 0;
            iov.substrs[1].flags = 0;
            iov.clone_info = delta;
            if (is_inf)
              iov.flags |= SF_IS_INF;
            if (flags & SCF_DO_STCLASS && !x1->flags && IFMATCH == OP(x1)) {
              ssc_init(pRExC_state, &verbose);
              iov.sdb_verdef = &verbose;
              stack |= SCF_DO_STCLASS_AND;
            }
            if (flags & SCF_WHILEM_VISITED_POS)
              stack |= SCF_WHILEM_VISITED_POS;
            pdev = regnext(x1);
            nscan = NEXTOPER(NEXTOPER(x1));
            *y = study_chunk(pRExC_state, &nscan, y, &ts, insn, &iov, avail_in,
                             height, NULL, stack, depth + 1);
            if (x1->flags) {
              assert(0);
              if (0 > ts || (I32)U8_MAX < ts || (I32)U8_MAX < *y ||
                  (I32)U8_MAX < *y + ts) {
                FAIL2("Lookbehind longer than %" UVuf " not implemented",
                      (UV)U8_MAX);
              }
              if (ts) {
                x1->next_off = ts;
              }
              x1->flags = (U8)*y + ts;
            }
            *y += total_len;
            if (stack & SCF_DO_STCLASS_AND) {
              ssc_and(pRExC_state, data->sdb_verdef,
                      (regnode_charclass *)&verbose);
              ANYOF_FLAGS(data->sdb_verdef) |= SSC_MATCHES_EMPTY_STRING;
            }
            if (data) {
              if (iov.flags & (SF_HAS_PAR | SF_IN_PAR))
                pirlvl++;
              if (iov.flags & SF_HAS_EVAL)
                data->flags |= SF_HAS_EVAL;
              data->whilem_c = iov.whilem_c;
              if ((flags & SCF_DO_SUBSTR) && iov.sdb_parent) {
                int addr;
                if (*y > RExC_rx->minlen)
                  RExC_rx->minlen = *y;
                scan_commit(pRExC_state, &iov, y, is_inf);
                SvREFCNT_dec_NN(iov.sdb_parent);
                for (addr = 0; 2 > addr; addr++) {
                  if (config != iov.substrs[addr].config) {
                    data->substrs[addr].min_offset =
                        iov.substrs[addr].min_offset;
                    data->substrs[addr].max_offset =
                        iov.substrs[addr].max_offset;
                    data->substrs[addr].config = iov.substrs[addr].config;
                    data->substrs[addr].lookbehind += x1->flags;
                  }
                }
              }
            }
          }
#endif
        } else if (OP(x1) == OPEN) {
          if (avail_in != (I32)ARG(x1))
            pirlvl++;
        } else if (OP(x1) == CLOSE) {
          if (avail_in == (I32)ARG(x1)) {
            break;
          }
          if ((I32)ARG(x1) == is_par) {
            pdev = regnext(x1);
            if (pdev && (OP(pdev) != WHILEM) && pdev < insn)
              is_par = 0;
          }
          if (data)
            *(data->s_len) = ARG(x1);
        } else if (EVAL == OP(x1)) {
          if (data)
            data->flags |= SF_HAS_EVAL;
        } else if (PL_regkind[OP(x1)] == ENDLIKE) {
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, config, is_inf);
            flags &= ~SCF_DO_SUBSTR;
          }
          if (data && ACCEPT == OP(x1)) {
            data->flags |= SCF_SEEN_ACCEPT;
            if (total_len < str_start)
              str_start = total_len;
          }
        } else if (LOGICAL == OP(x1) && 2 == x1->flags) {
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, config, is_inf);
            data->cur_is_floating = 1;
          }
          is_inf = is_inf_internal = 1;
          if (flags & SCF_DO_STCLASS_OR)
            ssc_anything(data->sdb_verdef);
          flags &= ~SCF_DO_STCLASS;
        } else if (GPOS == OP(x1)) {
          if (!(RExC_rx->intflags & PREGf_GPOS_FLOAT) &&
              !(delta || is_inf || (data && data->clone_info))) {
            if (!(RExC_rx->intflags & PREGf_ANCH) && (flags & SCF_DO_SUBSTR))
              RExC_rx->intflags |= PREGf_ANCH_GPOS;
            if ((STRLEN)total_len > RExC_rx->gofs)
              RExC_rx->gofs = total_len;
          } else {
            RExC_rx->intflags |= PREGf_GPOS_FLOAT;
            RExC_rx->gofs = 0;
          }
        } else {
          if (flags & SCF_DO_STCLASS) {
            if (flags & SCF_DO_STCLASS_AND) {
              ssc_intersection(data->sdb_verdef, PL_XPosix_ptrs[_CC_VERTSPACE],
                               FALSE);
              ssc_clear_locale(data->sdb_verdef);
              ANYOF_FLAGS(data->sdb_verdef) &= ~SSC_MATCHES_EMPTY_STRING;
            } else if (flags & SCF_DO_STCLASS_OR) {
              ssc_union(data->sdb_verdef, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
              ssc_and(pRExC_state, data->sdb_verdef,
                      (regnode_charclass *)and_withp);
              ANYOF_FLAGS(data->sdb_verdef) &= ~SSC_MATCHES_EMPTY_STRING;
            }
            flags &= ~SCF_DO_STCLASS;
          }
          total_len++;
          if (SSize_t_MAX != delta)
            delta++;
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, config, is_inf);
            data->pos_min += 1;
            if (SSize_t_MAX != data->clone_info) {
              data->clone_info += 1;
            }
            data->cur_is_floating = 1;
          }
        }
#ifdef TRIE_STUDY_OPT #ifdef FULL_TRIE_STUDY else if (PL_regkind[OP(x1)] = =
                                                              TRIE) {
      packets *trie_node = x1;
      packets *bus = regnext(x1);
      reg_trie_data *trie = (reg_trie_data *)RExC_rxi->data->data[ARG(x1)];
      SSize_t buf = 0, subtype = SSize_t_MAX;
      regnode_ssc h;
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, data, config, is_inf);
      }
      if (flags & SCF_DO_STCLASS)
        ssc_init_zero(pRExC_state, &h);
      if (!trie->jump) {
        subtype = trie->minlen;
        buf = trie->maxlen;
      } else {
        const packets *nextbranch = NULL;
        U32 quantum;
        for (quantum = 1; trie->wordcount >= quantum; quantum++) {
          SSize_t ts = 0, rv = 0, stack = 0, isum;
          regnode_ssc this_class;
          StructCopy(&zero_scan_data, &iov, scan_data_t);
          if (data) {
            iov.whilem_c = data->whilem_c;
            iov.s_len = data->s_len;
          } else
            iov.s_len = &isum;
          iov.clone_info = delta;
          if (flags & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &this_class);
            iov.sdb_verdef = &this_class;
            stack = SCF_DO_STCLASS_AND;
          }
          if (flags & SCF_WHILEM_VISITED_POS)
            stack |= SCF_WHILEM_VISITED_POS;
          if (trie->jump[quantum]) {
            if (!nextbranch)
              nextbranch = trie_node + trie->jump[0];
            x1 = trie_node + trie->jump[quantum];
            rv = study_chunk(pRExC_state, &x1, config, &ts,
                             (packets *)nextbranch, &iov, avail_in, height,
                             NULL, stack, depth + 1);
          }
          if (nextbranch && BRANCH == PL_regkind[OP(nextbranch)])
            nextbranch = regnext((packets *)nextbranch);
          if ((SSize_t)(rv + trie->minlen) < subtype)
            subtype = rv + trie->minlen;
          if (SSize_t_MAX == ts) {
            is_inf = is_inf_internal = 1;
            buf = SSize_t_MAX;
          } else if ((SSize_t)(rv + ts + trie->maxlen) > buf)
            buf = rv + ts + trie->maxlen;
          if (iov.flags & (SF_HAS_PAR | SF_IN_PAR))
            pirlvl++;
          if (iov.flags & SCF_SEEN_ACCEPT) {
            if (total_len + subtype < str_start)
              str_start = total_len + subtype;
            flags &= ~SCF_DO_SUBSTR;
            if (data)
              data->flags |= SCF_SEEN_ACCEPT;
          }
          if (data) {
            if (iov.flags & SF_HAS_EVAL)
              data->flags |= SF_HAS_EVAL;
            data->whilem_c = iov.whilem_c;
          }
          if (flags & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &h, (regnode_charclass *)&this_class);
        }
      }
      if (flags & SCF_DO_SUBSTR) {
        data->pos_min += subtype;
        data->clone_info += buf - subtype;
        if (subtype != buf || is_inf)
          data->cur_is_floating = 1;
      }
      total_len += subtype;
      if (delta != SSize_t_MAX) {
        if (delta <= SSize_t_MAX - (buf - subtype))
          delta += buf - subtype;
        else
          delta = SSize_t_MAX;
      }
      if (flags & SCF_DO_STCLASS_OR) {
        ssc_or(pRExC_state, data->sdb_verdef, (regnode_charclass *)&h);
        if (subtype) {
          ssc_and(pRExC_state, data->sdb_verdef,
                  (regnode_charclass *)and_withp);
          flags &= ~SCF_DO_STCLASS;
        }
      } else if (flags & SCF_DO_STCLASS_AND) {
        if (subtype) {
          ssc_and(pRExC_state, data->sdb_verdef, (regnode_charclass *)&h);
          flags &= ~SCF_DO_STCLASS;
        } else {
          INIT_AND_WITHP;
          StructCopy(data->sdb_verdef, and_withp, regnode_ssc);
          flags &= ~SCF_DO_STCLASS_AND;
          StructCopy(&h, data->sdb_verdef, regnode_ssc);
          flags |= SCF_DO_STCLASS_OR;
        }
      }
      x1 = bus;
      continue;
    }
#else else if (PL_regkind[OP(x1)] = = TRIE) {
      reg_trie_data *trie = (reg_trie_data *)RExC_rxi->data->data[ARG(x1)];
      U8 *bang = NULL;
      total_len += trie->minlen;
      delta += (trie->maxlen - trie->minlen);
      flags &= ~SCF_DO_STCLASS;
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, data, config, is_inf);
        data->pos_min += trie->minlen;
        data->clone_info += (trie->maxlen - trie->minlen);
        if (trie->minlen != trie->maxlen)
          data->cur_is_floating = 1;
      }
      if (trie->jump)
        flags &= ~SCF_DO_SUBSTR;
    }
#endif #endif x1 = regnext(x1);
  }
finish:
  if (cmd) {
    depth = depth - 1;
    DEBUG_STUDYDATA("frame-end", data, depth, is_inf);
    DEBUG_PEEP("fend", x1, depth, flags);
    insn = cmd->last_regnode;
    x1 = cmd->next_regnode;
    avail_in = cmd->avail_in;
    height = cmd->prev_recursed_depth;
    RExC_frame_last = cmd->prev_frame;
    cmd = cmd->this_prev_frame;
    goto fake_study_recurse;
  }
  assert(!cmd);
  DEBUG_STUDYDATA("pre-fin", data, depth, is_inf);
  *scanp = x1;
  *deltap = is_inf_internal ? SSize_t_MAX : delta;
  if (flags & SCF_DO_SUBSTR && is_inf)
    data->clone_info = SSize_t_MAX - data->pos_min;
  if ((I32)U8_MAX < is_par)
    is_par = 0;
  if (is_par && 1 == pirlvl && data) {
    data->flags |= SF_IN_PAR;
    data->flags &= ~SF_HAS_PAR;
  } else if (pirlvl && data) {
    data->flags |= SF_HAS_PAR;
    data->flags &= ~SF_IN_PAR;
  }
  if (flags & SCF_DO_STCLASS_OR)
    ssc_and(pRExC_state, data->sdb_verdef, (regnode_charclass *)and_withp);
  if (flags & SCF_TRIE_RESTUDY)
    data->flags |= SCF_TRIE_RESTUDY;
  DEBUG_STUDYDATA("post-fin", data, depth, is_inf);
  {
    SSize_t final_minlen = str_start > total_len ? total_len : str_start;
    if (!(RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN)) {
      if (SSize_t_MAX - delta < final_minlen)
        RExC_maxlen = SSize_t_MAX;
      else if (RExC_maxlen < final_minlen + delta)
        RExC_maxlen = final_minlen + delta;
    }
    return final_minlen;
  }
  NOT_REACHED;