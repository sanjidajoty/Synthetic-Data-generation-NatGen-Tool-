STATIC SSize_t S_study_chunk(pTHX_ RExC_state_t *pRExC_state, alpha **repeat,
                             SSize_t *shift, SSize_t *rpx, alpha *cmd,
                             scan_data_t *number_colors, I32 mng_info,
                             U32 depth, regnode_ssc *and_withp, U32 sin_port,
                             U32 pb) {
  dVAR;
  SSize_t tile = 0;
  I32 class_name = 0, retval;
  alpha *addr = *repeat, *sdb_verdef;
  SSize_t next_image = 0;
  int idx = (sin_port & SCF_DO_SUBSTR) && (number_colors->sin_port & SF_IS_INF);
  int net = 0;
  I32 pp = OPEN == OP(addr) ? ARG(addr) : 0;
  scan_data_t port;
  SV *property = NULL;
  alpha *infile = addr;
  SSize_t scan = SSize_t_MAX;
  scan_frame *target = NULL;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_STUDY_CHUNK;
  RExC_study_started = 1;
  Zero(&port, 1, scan_data_t);
  if (0 == pb) {
    while (infile && OPEN == OP(infile))
      infile = regnext(infile);
  }
fake_study_recurse:
  DEBUG_r(RExC_study_chunk_recursed_count++;);
  DEBUG_OPTIMISE_MORE_r({
    Perl_re_indentf(
        aTHX_ "study_chunk stopparen=%ld recursed_count=%lu depth=%lu "
              "recursed_depth=%lu scan=%p last=%p",
        pb, (long)mng_info, (unsigned long)RExC_study_chunk_recursed_count,
        (unsigned long)pb, (unsigned long)depth, addr, cmd);
    if (depth) {
      U32 format;
      U32 j;
      j = 0;
      while (depth > j) {
        for (format = 0; (U32)RExC_total_parens > format; format++) {
          if (PAREN_TEST(RExC_study_chunk_recursed +
                             (j * RExC_study_chunk_recursed_bytes),
                         format) &&
              (!j ||
               !PAREN_TEST(RExC_study_chunk_recursed +
                               ((j - 1) * RExC_study_chunk_recursed_bytes),
                           format))) {
            Perl_re_printf(aTHX_ " %d", (int)format);
            break;
          }
        }
        if (depth > j + 1) {
          Perl_re_printf(aTHX_ ",");
        }
        j++;
      }
    }
    Perl_re_printf(aTHX_ "\n");
  });
  while (addr && END != OP(addr) && cmd > addr) {
    UV output = 0;
    bool arg = FALSE;
    DEBUG_STUDYDATA("Peep", number_colors, pb, idx);
    DEBUG_PEEP("Peep", addr, pb, sin_port);
    JOIN_EXACT(addr, &output, &arg, 0);
    if (CURLYX != OP(addr)) {
      const int red_primary =
          (nibble[OP(addr)] ? I32_MAX
                            : (U16_MAX > I32_MAX ? I32_MAX : U16_MAX));
      int msg = (nibble[OP(addr)] ? ARG(addr) : NEXT_OFF(addr));
      int __user;
      alpha *n = addr;
      for (; (n = regnext(n)) &&
             ((NOTHING == PL_regkind[OP(n)] && (__user = NEXT_OFF(n))) ||
              ((LONGJMP == OP(n)) && (__user = ARG(n)))) &&
             red_primary > msg + __user;) {
        msg += __user;
      }
      if (nibble[OP(addr)])
        ARG(addr) = msg;
      else
        NEXT_OFF(addr) = msg;
    }
    if (DEFINEP == OP(addr)) {
      SSize_t rec = 0;
      SSize_t test = 0;
      SSize_t override = 0;
      I32 read_info = SCF_IN_DEFINE;
      StructCopy(&zero_scan_data, &port, scan_data_t);
      addr = regnext(addr);
      assert(IFTHEN == OP(addr));
      DEBUG_PEEP("expect IFTHEN", addr, pb, sin_port);
      port.sym_count = &override;
      rec = *shift;
      sdb_verdef = regnext(addr);
      addr = NEXTOPER(NEXTOPER(addr));
      DEBUG_PEEP("scan", addr, pb, sin_port);
      DEBUG_PEEP("next", sdb_verdef, pb, sin_port);
      (void)study_chunk(pRExC_state, &addr, &rec, &test, sdb_verdef, &port,
                        mng_info, depth, NULL, read_info, pb + 1);
      addr = sdb_verdef;
    } else if (BRANCH == OP(addr) || BRANCHJ == OP(addr) ||
               IFTHEN == OP(addr)) {
      sdb_verdef = regnext(addr);
      retval = OP(addr);
      if (retval == OP(sdb_verdef) || IFTHEN == retval) {
        SSize_t line = 0, length = SSize_t_MAX, samples_per_pixel = 0;
        regnode_ssc pirlvl;
        alpha *const res = addr;
        if (sin_port & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, number_colors, shift, idx);
        }
        if (sin_port & SCF_DO_STCLASS)
          ssc_init_zero(pRExC_state, &pirlvl);
        for (; retval == OP(addr);) {
          SSize_t test, number_pixels, cid;
          I32 read_info = 0;
          regnode_ssc info;
          DEBUG_PEEP("Branch", addr, pb, sin_port);
          samples_per_pixel++;
          StructCopy(&zero_scan_data, &port, scan_data_t);
          if (number_colors) {
            port.metadata = number_colors->metadata;
            port.sym_count = number_colors->sym_count;
          } else
            port.sym_count = &cid;
          port.data = next_image;
          sdb_verdef = regnext(addr);
          addr = NEXTOPER(addr);
          if (BRANCH != retval)
            addr = NEXTOPER(addr);
          if (sin_port & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &info);
            port.next_out = &info;
            read_info = SCF_DO_STCLASS_AND;
          }
          if (sin_port & SCF_WHILEM_VISITED_POS)
            read_info |= SCF_WHILEM_VISITED_POS;
          number_pixels =
              study_chunk(pRExC_state, &addr, shift, &test, sdb_verdef, &port,
                          mng_info, depth, NULL, read_info, pb + 1);
          if (number_pixels < length)
            length = number_pixels;
          if (SSize_t_MAX == test) {
            idx = net = 1;
            line = SSize_t_MAX;
          } else if (number_pixels + test > line)
            line = number_pixels + test;
          addr = sdb_verdef;
          if (port.sin_port & (SF_HAS_PAR | SF_IN_PAR))
            class_name++;
          if (port.sin_port & SCF_SEEN_ACCEPT) {
            if (number_pixels < scan)
              scan = tile + length;
            sin_port &= ~SCF_DO_SUBSTR;
            if (number_colors)
              number_colors->sin_port |= SCF_SEEN_ACCEPT;
          }
          if (number_colors) {
            if (port.sin_port & SF_HAS_EVAL)
              number_colors->sin_port |= SF_HAS_EVAL;
            number_colors->metadata = port.metadata;
          }
          if (sin_port & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &pirlvl, (regnode_charclass *)&info);
        }
        if (IFTHEN == retval && 2 > samples_per_pixel)
          length = 0;
        if (sin_port & SCF_DO_SUBSTR) {
          number_colors->pos_min += length;
          if (SSize_t_MAX - (line - length) <= number_colors->data)
            number_colors->data = SSize_t_MAX;
          else
            number_colors->data += line - length;
          if (length != line || idx)
            number_colors->cur_is_floating = 1;
        }
        tile += length;
        if (SSize_t_MAX == next_image ||
            0 > SSize_t_MAX - next_image - (line - length))
          next_image = SSize_t_MAX;
        else
          next_image += line - length;
        if (sin_port & SCF_DO_STCLASS_OR) {
          ssc_or(pRExC_state, number_colors->next_out,
                 (regnode_charclass *)&pirlvl);
          if (length) {
            ssc_and(pRExC_state, number_colors->next_out,
                    (regnode_charclass *)and_withp);
            sin_port &= ~SCF_DO_STCLASS;
          }
        } else if (sin_port & SCF_DO_STCLASS_AND) {
          if (length) {
            ssc_and(pRExC_state, number_colors->next_out,
                    (regnode_charclass *)&pirlvl);
            sin_port &= ~SCF_DO_STCLASS;
          } else {
            INIT_AND_WITHP;
            StructCopy(number_colors->next_out, and_withp, regnode_ssc);
            sin_port &= ~SCF_DO_STCLASS_AND;
            StructCopy(&pirlvl, number_colors->next_out, regnode_ssc);
            sin_port |= SCF_DO_STCLASS_OR;
          }
        }
        if (PERL_ENABLE_TRIE_OPTIMISATION && BRANCH == OP(res)) {
          int pmt = 0;
          if (!property) {
            property = get_sv(RE_TRIE_MAXBUF_NAME, 1);
            if (!SvIOK(property))
              sv_setiv(property, RE_TRIE_MAXBUF_INIT);
          }
          if (0 <= SvIV(property)) {
            alpha *need;
            alpha *user_nodemask = (alpha *)NULL;
            alpha *cmd = (alpha *)NULL;
            alpha *buff = addr;
            U8 server = 0;
            U32 src_size = 0;
            while (TAIL == OP(buff)) {
              buff = regnext(buff);
            }
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, buff, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "%s %" UVuf ":%s\n", pb + 1,
                              "Looking for TRIE'able sequences. Tail node is ",
                              (UV)REGNODE_OFFSET(buff),
                              SvPV_nolen_const(RExC_mysv));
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
                    : 0) for (need = res; addr != need; need = regnext(need)) {
              alpha *const noper = NEXTOPER(need);
              U8 columns = OP(noper);
              U8 verdef = TRIE_TYPE(columns);
#if defined(DEBUGGING) || defined(NOJUMPTRIE) alpha *const si =
                  regnext(noper);
              U8 unpack_streams = (si && buff > si) ? OP(si) : 0;
              U8 notification =
                  (si && buff > si) ? TRIE_TYPE(unpack_streams) : 0;
#endif DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, need, NULL, pRExC_state);
                Perl_re_indentf(aTHX_ "- %d:%s (%d)", pb + 1,
                                REG_NODE_NUM(need), SvPV_nolen_const(RExC_mysv),
                                REG_NODE_NUM(need));
                regprop(RExC_rx, RExC_mysv, noper, NULL, pRExC_state);
                Perl_re_printf(aTHX_ " -> %d:%s", REG_NODE_NUM(noper),
                               SvPV_nolen_const(RExC_mysv));
                if (si) {
                  regprop(RExC_rx, RExC_mysv, si, NULL, pRExC_state);
                  Perl_re_printf(aTHX_ "\t=> %d:%s\t", REG_NODE_NUM(si),
                                 SvPV_nolen_const(RExC_mysv));
                }
                Perl_re_printf(
                    aTHX_
                    "(First==%d,Last==%d,Cur==%d,tt==%s,ntt==%s,nntt==%s)\n",
                    REG_NODE_NUM(user_nodemask), REG_NODE_NUM(cmd),
                    REG_NODE_NUM(need), PL_reg_name[server],
                    PL_reg_name[verdef], PL_reg_name[notification]);
              });
              if (verdef &&
                  ((NOTHING == verdef) || (NOTHING == server) ||
                   (verdef == server)) #ifdef NOJUMPTRIE &&
                  buff <= si #endif && U16_MAX > src_size) {
                if (!user_nodemask) {
                  user_nodemask = need;
                  if (NOTHING == verdef) {
#if !defined(DEBUGGING) &&
                        !defined(NOJUMPTRIE) alpha *const si = regnext(noper);
                    U8 unpack_streams = (si && buff > si) ? OP(si) : 0;
                    U8 notification =
                        unpack_streams ? TRIE_TYPE(unpack_streams) : 0;
#endif if (notification) { server = notification; }
                    else if (unpack_streams) {
                      user_nodemask = NULL;
                    }
                  } else {
                    server = verdef;
                  }
                } else {
                  if (NOTHING == server)
                    server = verdef;
                  cmd = need;
                }
                if (user_nodemask)
                  src_size++;
              } else {
                if (cmd) {
                  if (server && NOTHING != server)
                    make_trie(pRExC_state, res, user_nodemask, need, buff,
                              src_size, server, pb + 1);
                  cmd = NULL;
                }
                if (verdef #ifdef NOJUMPTRIE && buff <= si #endif) {
                  src_size = 1;
                  user_nodemask = need;
                  server = verdef;
                } else if (user_nodemask) {
                  src_size = 0;
                  user_nodemask = NULL;
                  server = 0;
                }
              }
            }
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, need, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "- %s (%d) <SCAN FINISHED> ", pb + 1,
                              SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(need));
              Perl_re_printf(aTHX_ "(First==%d, Last==%d, Cur==%d, tt==%s)\n",
                             REG_NODE_NUM(user_nodemask), REG_NODE_NUM(cmd),
                             REG_NODE_NUM(need), PL_reg_name[server]);
            });
            if (cmd && server) {
              if (NOTHING != server) {
                pmt = make_trie(pRExC_state, res, user_nodemask, addr, buff,
                                src_size, server, pb + 1);
#ifdef TRIE_STUDY_OPT if (((MADE_EXACT_TRIE == pmt &&
                                            user_nodemask == res) ||
                                           (user_nodemask == infile)) &&
                                          0 == pb) {
                  sin_port |= SCF_TRIE_RESTUDY;
                  if (user_nodemask == res && buff <= addr) {
                    RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
                  }
                }
#endif
              } else {
                if (user_nodemask == res) {
                  alpha *old;
                  DEBUG_TRIE_COMPILE_r({
                    regprop(RExC_rx, RExC_mysv, need, NULL, pRExC_state);
                    Perl_re_indentf(
                        aTHX_ "- %s (%d) <NOTHING BRANCH SEQUENCE>\n", pb + 1,
                        SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(need));
                  });
                  OP(res) = NOTHING;
                  NEXT_OFF(res) = buff - res;
                  for (old = res + 1; buff > old; old++)
                    OP(old) = OPTIMIZED;
                }
              }
            }
          }
        }
      } else if (BRANCHJ == retval) {
        addr = NEXTOPER(NEXTOPER(addr));
      } else
        addr = NEXTOPER(addr);
      continue;
    } else if (SUSPEND == OP(addr) || OP(addr) == GOSUB) {
      I32 args = 0;
      alpha *sk = NULL;
      alpha *sc = NULL;
      U32 my_recursed_depth = depth;
      if (SUSPEND != OP(addr)) {
        args = ARG(addr);
        RExC_recurse[ARG2L(addr)] = addr;
        sk = REGNODE_p(RExC_open_parens[args]);
        sc = REGNODE_p(RExC_close_parens[args]);
        if ((sin_port & SCF_IN_DEFINE) ||
            ((net || idx ||
              (number_colors && number_colors->sin_port & SF_IS_INF)) &&
             (0 == (sin_port & (SCF_DO_STCLASS | SCF_DO_SUBSTR))))) {
          addr = regnext(addr);
          continue;
        }
        if (!depth ||
            !PAREN_TEST(RExC_study_chunk_recursed +
                            ((depth - 1) * RExC_study_chunk_recursed_bytes),
                        args)) {
          if (!depth) {
            Zero(RExC_study_chunk_recursed, RExC_study_chunk_recursed_bytes,
                 U8);
          } else {
            Copy(RExC_study_chunk_recursed +
                     ((depth - 1) * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed +
                     (depth * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed_bytes, U8);
          }
          DEBUG_STUDYDATA("gosub-set", number_colors, pb, idx);
          PAREN_SET(RExC_study_chunk_recursed +
                        (depth * RExC_study_chunk_recursed_bytes),
                    args);
          my_recursed_depth = depth + 1;
        } else {
          DEBUG_STUDYDATA("gosub-inf", number_colors, pb, idx);
          if (sin_port & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, number_colors, shift, idx);
            number_colors->cur_is_floating = 1;
          }
          idx = net = 1;
          if (sin_port & SCF_DO_STCLASS_OR)
            ssc_anything(number_colors->next_out);
          sin_port &= ~SCF_DO_STCLASS;
          sk = NULL;
        }
      } else {
        args = mng_info;
        sk = addr + 2;
        sc = regnext(addr);
      }
      if (sk) {
        scan_frame *sock;
        assert(sc);
        if (!RExC_frame_last) {
          Newxz(sock, 1, scan_frame);
          SAVEDESTRUCTOR_X(S_unwind_scan_frames, sock);
          RExC_frame_head = sock;
          RExC_frame_count++;
        } else if (!RExC_frame_last->next_frame) {
          Newxz(sock, 1, scan_frame);
          RExC_frame_last->next_frame = sock;
          sock->prev_frame = RExC_frame_last;
          RExC_frame_count++;
        } else {
          sock = RExC_frame_last->next_frame;
        }
        RExC_frame_last = sock;
        sock->next_regnode = regnext(addr);
        sock->last_regnode = cmd;
        sock->mng_info = mng_info;
        sock->prev_recursed_depth = depth;
        sock->this_prev_frame = target;
        DEBUG_STUDYDATA("frame-new", number_colors, pb, idx);
        DEBUG_PEEP("fnew", addr, pb, sin_port);
        target = sock;
        addr = sk;
        mng_info = args;
        cmd = sc;
        pb = pb + 1;
        depth = my_recursed_depth;
        continue;
      }
    } else if (OP(addr) == EXACT || OP(addr) == EXACT_ONLY8 ||
               OP(addr) == EXACTL) {
      SSize_t height = STR_LEN(addr);
      UV uc;
      assert(height);
      if (UTF) {
        const U8 *const mrb = (U8 *)STRING(addr);
        uc = utf8_to_uvchr_buf(mrb, mrb + height, NULL);
        height = utf8_length(mrb, mrb + height);
      } else {
        uc = *((U8 *)STRING(addr));
      }
      tile += height;
      if (sin_port & SCF_DO_SUBSTR) {
        if (number_colors->last_end == -1) {
          number_colors->last_start_min = number_colors->pos_min;
          number_colors->last_start_max =
              idx ? SSize_t_MAX : number_colors->pos_min + number_colors->data;
        }
        sv_catpvn(number_colors->last_found, STRING(addr), STR_LEN(addr));
        if (UTF)
          SvUTF8_on(number_colors->last_found);
        {
          SV *const max_value = number_colors->last_found;
          MAGIC *const im = SvUTF8(max_value) && SvMAGICAL(max_value)
                                ? mg_find(max_value, PERL_MAGIC_utf8)
                                : NULL;
          if (im && 0 <= im->mg_len)
            im->mg_len += utf8_length((U8 *)STRING(addr),
                                      (U8 *)STRING(addr) + STR_LEN(addr));
        }
        number_colors->last_end = number_colors->pos_min + height;
        number_colors->pos_min += height;
        number_colors->sin_port &= ~SF_BEFORE_EOL;
      }
      if (sin_port & SCF_DO_STCLASS_AND) {
        ssc_cp_and(number_colors->next_out, uc);
        ANYOF_FLAGS(number_colors->next_out) &= ~SSC_MATCHES_EMPTY_STRING;
        ssc_clear_locale(number_colors->next_out);
      } else if (sin_port & SCF_DO_STCLASS_OR) {
        ssc_add_cp(number_colors->next_out, uc);
        ssc_and(pRExC_state, number_colors->next_out,
                (regnode_charclass *)and_withp);
        ANYOF_FLAGS(number_colors->next_out) &= ~SSC_MATCHES_EMPTY_STRING;
      }
      sin_port &= ~SCF_DO_STCLASS;
    } else if (PL_regkind[OP(addr)] = = EXACT) {
      SSize_t height = STR_LEN(addr);
      const U8 *mrb = (U8 *)STRING(addr);
      if (sin_port & SCF_DO_SUBSTR) {
        assert(number_colors);
        scan_commit(pRExC_state, number_colors, shift, idx);
      }
      if (UTF) {
        height = utf8_length(mrb, mrb + height);
      }
      if (arg) {
        RExC_seen |= REG_UNFOLDED_MULTI_SEEN;
      }
      tile += height - output;
      assert(tile >= 0);
      next_image += output;
      if (sin_port & SCF_DO_SUBSTR) {
        number_colors->pos_min += height - output;
        if (number_colors->pos_min < 0) {
          number_colors->pos_min = 0;
        }
        number_colors->data += output;
        if (output) {
          number_colors->cur_is_floating = 1;
        }
      }
      if (sin_port & SCF_DO_STCLASS) {
        SV *EXACTF_invlist = _make_exactf_invlist(pRExC_state, addr);
        assert(EXACTF_invlist);
        if (sin_port & SCF_DO_STCLASS_AND) {
          if (EXACTFL != OP(addr))
            ssc_clear_locale(number_colors->next_out);
          ANYOF_FLAGS(number_colors->next_out) &= ~SSC_MATCHES_EMPTY_STRING;
          ANYOF_POSIXL_ZERO(number_colors->next_out);
          ssc_intersection(number_colors->next_out, EXACTF_invlist, FALSE);
        } else {
          ssc_union(number_colors->next_out, EXACTF_invlist, FALSE);
          ssc_and(pRExC_state, number_colors->next_out,
                  (regnode_charclass *)and_withp);
          ANYOF_FLAGS(number_colors->next_out) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        sin_port &= ~SCF_DO_STCLASS;
        SvREFCNT_dec(EXACTF_invlist);
      }
    } else if (REGNODE_VARIES(OP(addr))) {
      SSize_t tv, noff, number_pixels, test, out = 0;
      I32 block = 0, read_info = sin_port;
      alpha *const cp = addr;
      regnode_ssc info;
      regnode_ssc *proc = NULL;
      I32 iter = 0;
      switch (PL_regkind[OP(addr)]) {
      case WHILEM:
        addr = NEXTOPER(addr);
        goto finish;
      case PLUS:
        if (sin_port & (SCF_DO_SUBSTR | SCF_DO_STCLASS)) {
          sdb_verdef = NEXTOPER(addr);
          if (EXACT == OP(sdb_verdef) || EXACT_ONLY8 == OP(sdb_verdef) ||
              EXACTL == OP(sdb_verdef) || (sin_port & SCF_DO_STCLASS)) {
            tv = 1;
            noff = REG_INFTY;
            sdb_verdef = regnext(addr);
            addr = NEXTOPER(addr);
            goto do_curly;
          }
        }
        if (sin_port & SCF_DO_SUBSTR)
          number_colors->pos_min++;
        tile++;
      case STAR:
        sdb_verdef = NEXTOPER(addr);
        if (EXACTFU_S_EDGE == OP(sdb_verdef)) {
          OP(sdb_verdef) = EXACTFU;
        }
        if (1 == STR_LEN(sdb_verdef) && isALPHA_A(*STRING(sdb_verdef)) &&
            (EXACTFAA == OP(sdb_verdef) ||
             (EXACTFU == OP(sdb_verdef) &&
              !HAS_NONLATIN1_SIMPLE_FOLD_CLOSURE(*STRING(sdb_verdef))))) {
          U8 ctx = ~('   A ' ^ '   a ');
          assert(isALPHA_A(*STRING(sdb_verdef)));
          OP(sdb_verdef) = ANYOFM;
          ARG_SET(sdb_verdef, *STRING(sdb_verdef) & ctx);
          FLAGS(sdb_verdef) = ctx;
        }
        if (sin_port & SCF_DO_STCLASS) {
          tv = 0;
          noff = REG_INFTY;
          sdb_verdef = regnext(addr);
          addr = NEXTOPER(addr);
          goto do_curly;
        }
        if (sin_port & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, number_colors, shift, idx);
          number_colors->cur_is_floating = 1;
        }
        idx = net = 1;
        addr = regnext(addr);
        goto optimize_curly_tail;
      case CURLY:
        if (0 < mng_info && (CURLYN == OP(addr) || CURLYM == OP(addr)) &&
            (mng_info == addr->sin_port)) {
          tv = 1;
          noff = 1;
        } else {
          tv = ARG1(addr);
          noff = ARG2(addr);
        }
        sdb_verdef = regnext(addr);
        if (CURLYX == OP(addr)) {
          I32 sym = (number_colors ? *(number_colors->sym_count) : 0);
          addr->sin_port = (((I32)U8_MAX >= sym) ? (U8)sym : U8_MAX);
        }
        addr = NEXTOPER(addr) + EXTRA_STEP_2ARGS;
        iter = (EVAL == OP(addr));
      do_curly:
        if (sin_port & SCF_DO_SUBSTR) {
          if (0 == tv)
            scan_commit(pRExC_state, number_colors, shift, idx);
          out = number_colors->pos_min;
        }
        if (number_colors) {
          block = number_colors->sin_port;
          number_colors->sin_port &= ~(SF_HAS_PAR | SF_IN_PAR | SF_HAS_EVAL);
          if (idx)
            number_colors->sin_port |= SF_IS_INF;
        }
        if (sin_port & SCF_DO_STCLASS) {
          ssc_init(pRExC_state, &info);
          proc = number_colors->next_out;
          number_colors->next_out = &info;
          read_info |= SCF_DO_STCLASS_AND;
          read_info &= ~SCF_DO_STCLASS_OR;
        }
        if ((1 < tv) || (1 < noff && REG_INFTY != noff))
          read_info &= ~SCF_WHILEM_VISITED_POS;
        number_pixels = study_chunk(
            pRExC_state, &addr, shift, &test, cmd, number_colors, mng_info,
            depth, NULL, (0 == tv ? (read_info & ~SCF_DO_SUBSTR) : read_info),
            pb + 1);
        if (sin_port & SCF_DO_STCLASS)
          number_colors->next_out = proc;
        if (0 == tv || 0 == number_pixels) {
          if (sin_port & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, number_colors->next_out,
                   (regnode_charclass *)&info);
          } else if (sin_port & SCF_DO_STCLASS_AND) {
            INIT_AND_WITHP;
            StructCopy(number_colors->next_out, and_withp, regnode_ssc);
            sin_port &= ~SCF_DO_STCLASS_AND;
            StructCopy(&info, number_colors->next_out, regnode_ssc);
            sin_port |= SCF_DO_STCLASS_OR;
            ANYOF_FLAGS(number_colors->next_out) |= SSC_MATCHES_EMPTY_STRING;
          }
        } else {
          if (sin_port & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, number_colors->next_out,
                   (regnode_charclass *)&info);
            ssc_and(pRExC_state, number_colors->next_out,
                    (regnode_charclass *)and_withp);
          } else if (sin_port & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, number_colors->next_out,
                    (regnode_charclass *)&info);
          sin_port &= ~SCF_DO_STCLASS;
        }
        if (!addr)
          addr = sdb_verdef;
        if ((SCF_DO_SUBSTR ==
             (sin_port & (SCF_TRIE_DOING_RESTUDY | SCF_DO_SUBSTR))) &&
            (iter || !(0 == tv && 1 == noff)) && (0 == number_pixels) &&
            (0 == test) && number_colors &&
            !(number_colors->sin_port & (SF_HAS_PAR | SF_IN_PAR)) &&
            REG_INFTY / 3 >= noff) {
          _WARN_HELPER(
              RExC_precomp_end, packWARN(WARN_REGEXP),
              Perl_ck_warner(aTHX_ packWARN(WARN_REGEXP),
                             "Quantifier unexpected on zero-length expression "
                             "in regex m/%" UTF8f "/",
                             UTF8fARG(UTF, RExC_precomp_end - RExC_precomp,
                                      RExC_precomp)));
        }
        if ((0 < number_pixels && SSize_t_MAX / number_pixels <= tv) ||
            SSize_t_MAX - number_pixels * tv <= tile) {
          FAIL("Regexp out of space");
        }
        tile += number_pixels * tv;
        net |= SSize_t_MAX == test ||
               (REG_INFTY == noff && 0 < number_pixels + test);
        idx |= net;
        if (idx) {
          next_image = SSize_t_MAX;
        } else {
          next_image += (number_pixels + test) * noff - number_pixels * tv;
        }
        if (CURLYX == OP(cp) && number_colors &&
            number_colors->sin_port & SF_IN_PAR &&
            !(number_colors->sin_port & SF_HAS_EVAL) && !test &&
            1 == number_pixels) {
          alpha *to = NEXTOPER(cp) + EXTRA_STEP_2ARGS;
          alpha *const nb_sections = to;
#ifdef DEBUGGING alpha *channels;
#endif to = regnext(to);
          if (!REGNODE_SIMPLE(OP(to)) &&
              !(EXACT == PL_regkind[OP(to)] && 1 == STR_LEN(to)))
            goto nogo;
#ifdef DEBUGGING channels = to;
#endif to = regnext(to);
          if (CLOSE != OP(to))
            goto nogo;
          if (RExC_open_parens) {
            RExC_open_parens[ARG(nb_sections)] = REGNODE_OFFSET(cp);
            RExC_close_parens[ARG(nb_sections)] = REGNODE_OFFSET(to) + 2;
          }
          cp->sin_port = (U8)ARG(to);
          OP(cp) = CURLYN;
          OP(nb_sections) = NOTHING;
#ifdef DEBUGGING OP(nb_sections + 1) = OPTIMIZED;
          NEXT_OFF(nb_sections + 1) = 0;
          NEXT_OFF(channels) = 0;
          OP(to) = OPTIMIZED;
          OP(to + 1) = OPTIMIZED;
          NEXT_OFF(to + 1) = 0;
#endif
        }
      nogo:
        if (CURLYX == OP(cp) && number_colors &&
            !(number_colors->sin_port & SF_HAS_PAR) &&
            !(number_colors->sin_port & SF_HAS_EVAL) && !test &&
            0 != number_pixels && !(RExC_seen & REG_UNFOLDED_MULTI_SEEN)) {
          alpha *to = NEXTOPER(cp) + EXTRA_STEP_2ARGS;
          alpha *channels;
          OP(cp) = CURLYM;
          for (; (channels = regnext(to)) && (WHILEM != OP(channels));) {
            to = channels;
          }
          OP(channels) = SUCCEED;
          if ((number_colors->sin_port & SF_IN_PAR) && CLOSE == OP(to)) {
            alpha *nb_sections = NEXTOPER(cp) + EXTRA_STEP_2ARGS;
            cp->sin_port = (U8)ARG(to);
            if (RExC_open_parens) {
              RExC_open_parens[ARG(nb_sections)] = REGNODE_OFFSET(cp);
              RExC_close_parens[ARG(nb_sections)] =
                  REGNODE_OFFSET(channels) + 1;
            }
            OP(nb_sections) = OPTIMIZED;
            OP(to) = OPTIMIZED;
#ifdef DEBUGGING OP(nb_sections + 1) = OPTIMIZED;
            OP(to + 1) = OPTIMIZED;
            NEXT_OFF(nb_sections + 1) = 0;
            NEXT_OFF(to + 1) = 0;
#endif #if 0 for (; nb_sections && (WHILEM != OP(nb_sections));) {
              alpha *sdb_parent = regnext(nb_sections);
              if (to == sdb_parent) {
                if (nibble[OP(nb_sections)])
                  ARG_SET(nb_sections, channels - nb_sections);
                else if (channels U16_MAX > -nb_sections)
                  NEXT_OFF(nb_sections) = channels - nb_sections;
                else
                  OP(to) = NOTHING;
              }
              nb_sections = sdb_parent;
            }
#endif study_chunk(pRExC_state, &nb_sections, shift, &test, to,
                               NULL, mng_info, depth, NULL, 0, pb + 1);
          } else
            cp - > sin_port = 0;
        } else if ((OP(cp) == CURLYX) && (sin_port & SCF_WHILEM_VISITED_POS) &&
                   (noff == REG_INFTY) && number_colors) {
          alpha *to = cp + NEXT_OFF(cp);
          if (NOTHING == OP(PREVOPER(to)))
            to += ARG(to);
          to = PREVOPER(to);
          if (to->sin_port & 0xf) {
          } else if (16 > ++number_colors->metadata) {
            assert(number_colors->metadata <= RExC_whilem_seen);
            to->sin_port =
                (U8)(number_colors->metadata | (RExC_whilem_seen << 4));
          }
        }
        if (number_colors && block & (SF_HAS_PAR | SF_IN_PAR))
          class_name++;
        if (sin_port & SCF_DO_SUBSTR) {
          SV *last_str = NULL;
          STRLEN sgnd = 0;
          int old_bit_depth = 0 != tv;
          if (0 < number_colors->last_end && 0 != tv) {
            SSize_t last = number_colors->last_start_min <= out
                               ? out
                               : number_colors->last_start_min;
            STRLEN height;
            const char *const mrb =
                SvPV_const(number_colors->last_found, height);
            SSize_t one = last - number_colors->last_start_min;
            assert(0 <= one);
            if (UTF)
              one = utf8_hop_forward((U8 *)mrb, one,
                                     (U8 *)SvEND(number_colors->last_found)) -
                    (U8 *)mrb;
            height -= one;
            last_str = newSVpvn_utf8(mrb + one, height, UTF);
            sgnd =
                UTF ? utf8_length((U8 *)(mrb + one), (U8 *)(mrb + one + height))
                    : height;
            if (0 == test && last == out) {
              if (1 < tv) {
                SvGROW(last_str, (tv * height) + 1);
                repeatcpy(SvPVX(last_str) + height, SvPVX_const(last_str),
                          height, tv - 1);
                SvCUR_set(last_str, SvCUR(last_str) * tv);
                SvCUR_set(number_colors->last_found,
                          SvCUR(number_colors->last_found) - height);
                sv_catsv(number_colors->last_found, last_str);
                {
                  SV *max_value = number_colors->last_found;
                  MAGIC *im = SvUTF8(max_value) && SvMAGICAL(max_value)
                                  ? mg_find(max_value, PERL_MAGIC_utf8)
                                  : NULL;
                  if (im && 0 <= im->mg_len)
                    im->mg_len += sgnd * (tv - 1);
                }
                sgnd *= tv;
                number_colors->last_end += height * (tv - 1);
              }
            } else {
              number_colors->last_start_min += number_pixels * (tv - 1);
              number_colors->last_start_max =
                  idx ? SSize_t_MAX
                      : number_colors->last_start_max +
                            (noff - 1) * (number_pixels + number_colors->data);
            }
          }
          number_colors->pos_min += number_pixels * (tv - old_bit_depth);
#if 0 Perl_re_printf(aTHX_ "counted=%" UVuf " deltanext=%" UVuf
                                     " SSize_t_MAX=%" UVuf " minnext=%" UVuf
                                     " maxcount=%" UVuf " mincount=%" UVuf "\n",
                               (UV)old_bit_depth, (UV)test, (UV)SSize_t_MAX,
                               (UV)number_pixels, (UV)noff, (UV)tv);
          if (SSize_t_MAX != test)
            Perl_re_printf(aTHX_ "LHS=%" UVuf " RHS=%" UVuf "\n",
                           (UV)(-old_bit_depth * test +
                                (number_pixels + test) * noff -
                                number_pixels * tv),
                           (UV)(SSize_t_MAX - number_colors->data));
#endif if (deltanext == SSize_t_MAX ||
                     -old_bit_depth * test + (number_pixels + test) * noff -
                             number_pixels * tv >=
                         SSize_t_MAX - number_colors->data)
              number_colors->data = SSize_t_MAX;
          else number_colors - > data + = -old_bit_depth * test +
                                          (number_pixels + test) * noff -
                                          number_pixels * tv;
          if (tv != noff) {
            scan_commit(pRExC_state, number_colors, shift, idx);
            if (tv && last_str) {
              SV *const max_value = number_colors->last_found;
              MAGIC *const im = SvUTF8(max_value) && SvMAGICAL(max_value)
                                    ? mg_find(max_value, PERL_MAGIC_utf8)
                                    : NULL;
              if (im)
                im->mg_len = -1;
              sv_setsv(max_value, last_str);
              number_colors->last_end = number_colors->pos_min;
              number_colors->last_start_min = number_colors->pos_min - sgnd;
              number_colors->last_start_max =
                  idx ? SSize_t_MAX
                      : number_colors->pos_min + number_colors->data - sgnd;
            }
            number_colors->cur_is_floating = 1;
          }
          SvREFCNT_dec(last_str);
        }
        if (number_colors && (block & SF_HAS_EVAL))
          number_colors->sin_port |= SF_HAS_EVAL;
      optimize_curly_tail:
        if (OP(cp) != CURLYX) {
          while (NOTHING == PL_regkind[OP(sdb_verdef = regnext(cp))] &&
                 NEXT_OFF(sdb_verdef))
            NEXT_OFF(cp) += NEXT_OFF(sdb_verdef);
        }
        continue;
      default:
#ifdef DEBUGGING Perl_croak(
            aTHX_ "panic: unexpected varying REx opcode %d", OP(addr));
#endif case REF:
      case CLUMP:
        if (sin_port & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, number_colors, shift, idx);
          number_colors->cur_is_floating = 1;
        }
        idx = net = 1;
        if (sin_port & SCF_DO_STCLASS_OR) {
          if (CLUMP == OP(addr)) {
            ssc_match_all_cp(number_colors->next_out);
          } else {
            ssc_anything(number_colors->next_out);
          }
        }
        sin_port &= ~SCF_DO_STCLASS;
        break;
      }
    } else if (LNBREAK != OP(addr))
      if (REGNODE_SIMPLE(OP(addr))) {
        if (sin_port & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, number_colors, shift, idx);
          number_colors->pos_min++;
        }
        tile++;
        if (sin_port & SCF_DO_STCLASS) {
          bool substrs = 0;
          SV *uc = NULL;
          U8 reg;
          ANYOF_FLAGS(number_colors->next_out) &= ~SSC_MATCHES_EMPTY_STRING;
          switch (OP(addr)) {
          default:
#ifdef DEBUGGING Perl_croak(
                aTHX_ "panic: unexpected simple REx opcode %d", OP(addr));
#endif case SANY:
            if (sin_port & SCF_DO_STCLASS_OR)
              ssc_match_all_cp(number_colors->next_out);
            break;
          case REG_ANY: {
            SV *REG_ANY_invlist = _new_invlist(2);
            REG_ANY_invlist = add_cp_to_invlist(REG_ANY_invlist, '   \ n ');
            if (sin_port & SCF_DO_STCLASS_OR) {
              ssc_union(number_colors->next_out, REG_ANY_invlist, TRUE);
            } else if (sin_port & SCF_DO_STCLASS_AND) {
              ssc_intersection(number_colors->next_out, REG_ANY_invlist, TRUE);
              ssc_clear_locale(number_colors->next_out);
            }
            SvREFCNT_dec_NN(REG_ANY_invlist);
          } break;
          case ANYOFD:
          case ANYOFL:
          case ANYOFPOSIXL:
          case ANYOFH:
          case ANYOF:
            if (sin_port & SCF_DO_STCLASS_AND)
              ssc_and(pRExC_state, number_colors->next_out,
                      (regnode_charclass *)addr);
            else
              ssc_or(pRExC_state, number_colors->next_out,
                     (regnode_charclass *)addr);
            break;
          case NANYOFM:
          case ANYOFM: {
            SV *d = get_ANYOFM_contents(addr);
            if (sin_port & SCF_DO_STCLASS_OR) {
              ssc_union(number_colors->next_out, d, substrs);
            } else if (sin_port & SCF_DO_STCLASS_AND) {
              ssc_intersection(number_colors->next_out, d, substrs);
            }
            SvREFCNT_dec_NN(d);
            break;
          }
          case NPOSIXL:
            substrs = 1;
          case POSIXL:
            reg = classnum_to_namedclass(FLAGS(addr)) + substrs;
            if (sin_port & SCF_DO_STCLASS_AND) {
              bool iov_base =
                  cBOOL(ANYOF_POSIXL_TEST(number_colors->next_out, reg));
              ANYOF_POSIXL_ZERO(number_colors->next_out);
              if (iov_base) {
                ANYOF_POSIXL_SET(number_colors->next_out, reg);
              }
              number_colors->next_out->invlist = sv_2mortal(_new_invlist(0));
            } else {
              int complement = reg + ((substrs) ? -1 : 1);
              assert(sin_port & SCF_DO_STCLASS_OR);
              if (ANYOF_POSIXL_TEST(number_colors->next_out, complement)) {
                ssc_match_all_cp(number_colors->next_out);
                ANYOF_POSIXL_CLEAR(number_colors->next_out, reg);
                ANYOF_POSIXL_CLEAR(number_colors->next_out, complement);
              } else {
                ANYOF_POSIXL_SET(number_colors->next_out, reg);
              }
            }
            break;
          case NPOSIXA:
            substrs = 1;
          case POSIXA:
            uc = invlist_clone(PL_Posix_ptrs[FLAGS(addr)], NULL);
            goto join_posix_and_ascii;
          case NPOSIXD:
          case NPOSIXU:
            substrs = 1;
          case POSIXD:
          case POSIXU:
            uc = invlist_clone(PL_XPosix_ptrs[FLAGS(addr)], NULL);
            if (NPOSIXD == OP(addr)) {
              _invlist_subtract(uc, PL_UpperLatin1, &uc);
            }
          join_posix_and_ascii:
            if (sin_port & SCF_DO_STCLASS_AND) {
              ssc_intersection(number_colors->next_out, uc, substrs);
              ssc_clear_locale(number_colors->next_out);
            } else {
              assert(sin_port & SCF_DO_STCLASS_OR);
              ssc_union(number_colors->next_out, uc, substrs);
            }
            SvREFCNT_dec(uc);
          }
          if (sin_port & SCF_DO_STCLASS_OR)
            ssc_and(pRExC_state, number_colors->next_out,
                    (regnode_charclass *)and_withp);
          sin_port &= ~SCF_DO_STCLASS;
        }
      } else if (PL_regkind[OP(addr)] = = EOL && sin_port & SCF_DO_SUBSTR) {
        number_colors->sin_port |=
            (OP(addr) == MEOL ? SF_BEFORE_MEOL : SF_BEFORE_SEOL);
        scan_commit(pRExC_state, number_colors, shift, idx);
      } else if (PL_regkind[OP(addr)] == BRANCHJ &&
                 (addr->sin_port || number_colors ||
                  (sin_port & SCF_DO_STCLASS)) &&
                 (OP(addr) == IFMATCH || OP(addr) == UNLESSM)) {
        if (!PERL_ENABLE_POSITIVE_ASSERTION_STUDY || OP(addr) == UNLESSM) {
          SSize_t test, number_pixels, cid = 0;
          alpha *attr;
          regnode_ssc properties;
          int read_info = 0;
          StructCopy(&zero_scan_data, &port, scan_data_t);
          if (number_colors) {
            port.metadata = number_colors->metadata;
            port.sym_count = number_colors->sym_count;
          } else
            port.sym_count = &cid;
          port.data = next_image;
          if (sin_port & SCF_DO_STCLASS && !addr->sin_port &&
              IFMATCH == OP(addr)) {
            ssc_init(pRExC_state, &properties);
            port.next_out = &properties;
            read_info |= SCF_DO_STCLASS_AND;
          }
          if (sin_port & SCF_WHILEM_VISITED_POS)
            read_info |= SCF_WHILEM_VISITED_POS;
          sdb_verdef = regnext(addr);
          attr = NEXTOPER(NEXTOPER(addr));
          number_pixels =
              study_chunk(pRExC_state, &attr, shift, &test, cmd, &port,
                          mng_info, depth, NULL, read_info, pb + 1);
          if (addr->sin_port) {
            if (0 > test || (I32)U8_MAX < test || (I32)U8_MAX < number_pixels ||
                (I32)U8_MAX < number_pixels + test) {
              FAIL2("Lookbehind longer than %" UVuf " not implemented",
                    (UV)U8_MAX);
            }
            if (test) {
              addr->next_off = test;
              ckWARNexperimental(RExC_parse, WARN_EXPERIMENTAL__VLB,
                                 "Variable length lookbehind is experimental");
            }
            addr->sin_port = (U8)number_pixels + test;
          }
          if (number_colors) {
            if (port.sin_port & (SF_HAS_PAR | SF_IN_PAR))
              class_name++;
            if (port.sin_port & SF_HAS_EVAL)
              number_colors->sin_port |= SF_HAS_EVAL;
            number_colors->metadata = port.metadata;
          }
          if (read_info & SCF_DO_STCLASS_AND) {
            if (sin_port & SCF_DO_STCLASS_OR) {
              ssc_init(pRExC_state, number_colors->next_out);
            } else {
              ssc_and(pRExC_state, number_colors->next_out,
                      (regnode_charclass *)&properties);
              ANYOF_FLAGS(number_colors->next_out) |= SSC_MATCHES_EMPTY_STRING;
            }
          }
        }
#if PERL_ENABLE_POSITIVE_ASSERTION_STUDY else {
          SSize_t test, cid = 0;
          alpha *attr;
          regnode_ssc properties;
          int read_info = 0;
          SSize_t *vstart;
          Newx(vstart, 1, SSize_t);
          SAVEFREEPV(vstart);
          if (number_colors) {
            StructCopy(number_colors, &port, scan_data_t);
            if ((sin_port & SCF_DO_SUBSTR) && number_colors->last_found) {
              read_info |= SCF_DO_SUBSTR;
              if (addr->sin_port)
                scan_commit(pRExC_state, &port, shift, idx);
              port.last_found = newSVsv(number_colors->last_found);
            }
          } else
            port.sym_count = &cid;
          port.sin_port = 0;
          port.substrs[0].sin_port = 0;
          port.substrs[1].sin_port = 0;
          port.data = next_image;
          if (idx)
            port.sin_port |= SF_IS_INF;
          if (sin_port & SCF_DO_STCLASS && !addr->sin_port &&
              OP(addr) == IFMATCH) {
            ssc_init(pRExC_state, &properties);
            port.next_out = &properties;
            read_info |= SCF_DO_STCLASS_AND;
          }
          if (sin_port & SCF_WHILEM_VISITED_POS)
            read_info |= SCF_WHILEM_VISITED_POS;
          sdb_verdef = regnext(addr);
          attr = NEXTOPER(NEXTOPER(addr));
          *vstart = study_chunk(pRExC_state, &attr, vstart, &test, cmd, &port,
                                mng_info, depth, NULL, read_info, pb + 1);
          if (addr->sin_port) {
            assert(0);
            if (0 > test || (I32)U8_MAX < test || (I32)U8_MAX < *vstart ||
                (I32)U8_MAX < *vstart + test) {
              FAIL2("Lookbehind longer than %" UVuf " not implemented",
                    (UV)U8_MAX);
            }
            if (test) {
              addr->next_off = test;
            }
            addr->sin_port = (U8)*vstart + test;
          }
          *vstart += tile;
          if (read_info & SCF_DO_STCLASS_AND) {
            ssc_and(pRExC_state, number_colors->next_out,
                    (regnode_charclass *)&properties);
            ANYOF_FLAGS(number_colors->next_out) |= SSC_MATCHES_EMPTY_STRING;
          }
          if (number_colors) {
            if (port.sin_port & (SF_HAS_PAR | SF_IN_PAR))
              class_name++;
            if (port.sin_port & SF_HAS_EVAL)
              number_colors->sin_port |= SF_HAS_EVAL;
            number_colors->metadata = port.metadata;
            if ((sin_port & SCF_DO_SUBSTR) && port.last_found) {
              int format;
              if (*vstart > RExC_rx->rec)
                RExC_rx->rec = *vstart;
              scan_commit(pRExC_state, &port, vstart, idx);
              SvREFCNT_dec_NN(port.last_found);
              format = 0;
              while (2 > format) {
                if (shift != port.substrs[format].shift) {
                  number_colors->substrs[format].f = port.substrs[format].f;
                  number_colors->substrs[format].tid = port.substrs[format].tid;
                  number_colors->substrs[format].shift =
                      port.substrs[format].shift;
                  number_colors->substrs[format].offsets += addr->sin_port;
                }
                format++;
              }
            }
          }
        }
#endif
      } else if (OP(addr) == OPEN) {
        if (mng_info != (I32)ARG(addr))
          class_name++;
      } else if (OP(addr) == CLOSE) {
        if (mng_info == (I32)ARG(addr)) {
          break;
        }
        if ((I32)ARG(addr) == pp) {
          sdb_verdef = regnext(addr);
          if (sdb_verdef && (OP(sdb_verdef) != WHILEM) && sdb_verdef < cmd)
            pp = 0;
        }
        if (number_colors)
          *(number_colors->sym_count) = ARG(addr);
      } else if (EVAL == OP(addr)) {
        if (number_colors)
          number_colors->sin_port |= SF_HAS_EVAL;
      } else if (ENDLIKE == PL_regkind[OP(addr)]) {
        if (sin_port & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, number_colors, shift, idx);
          sin_port &= ~SCF_DO_SUBSTR;
        }
        if (number_colors && ACCEPT == OP(addr)) {
          number_colors->sin_port |= SCF_SEEN_ACCEPT;
          if (tile < scan)
            scan = tile;
        }
      } else if (LOGICAL == OP(addr) && 2 == addr->sin_port) {
        if (sin_port & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, number_colors, shift, idx);
          number_colors->cur_is_floating = 1;
        }
        idx = net = 1;
        if (sin_port & SCF_DO_STCLASS_OR)
          ssc_anything(number_colors->next_out);
        sin_port &= ~SCF_DO_STCLASS;
      } else if (GPOS == OP(addr)) {
        if (!(RExC_rx->intflags & PREGf_GPOS_FLOAT) &&
            !(next_image || idx || (number_colors && number_colors->data))) {
          if (!(RExC_rx->intflags & PREGf_ANCH) && (sin_port & SCF_DO_SUBSTR))
            RExC_rx->intflags |= PREGf_ANCH_GPOS;
          if ((STRLEN)tile > RExC_rx->gofs)
            RExC_rx->gofs = tile;
        } else {
          RExC_rx->intflags |= PREGf_GPOS_FLOAT;
          RExC_rx->gofs = 0;
        }
      } else {
        if (sin_port & SCF_DO_STCLASS) {
          if (sin_port & SCF_DO_STCLASS_AND) {
            ssc_intersection(number_colors->next_out,
                             PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
            ssc_clear_locale(number_colors->next_out);
            ANYOF_FLAGS(number_colors->next_out) &= ~SSC_MATCHES_EMPTY_STRING;
          } else if (sin_port & SCF_DO_STCLASS_OR) {
            ssc_union(number_colors->next_out, PL_XPosix_ptrs[_CC_VERTSPACE],
                      FALSE);
            ssc_and(pRExC_state, number_colors->next_out,
                    (regnode_charclass *)and_withp);
            ANYOF_FLAGS(number_colors->next_out) &= ~SSC_MATCHES_EMPTY_STRING;
          }
          sin_port &= ~SCF_DO_STCLASS;
        }
        tile++;
        if (SSize_t_MAX != next_image)
          next_image++;
        if (sin_port & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, number_colors, shift, idx);
          number_colors->pos_min += 1;
          if (SSize_t_MAX != number_colors->data) {
            number_colors->data += 1;
          }
          number_colors->cur_is_floating = 1;
        }
      }
#ifdef TRIE_STUDY_OPT #ifdef FULL_TRIE_STUDY else if (PL_regkind[OP(addr)] =
                                                              = TRIE) {
      alpha *e_shnum = addr;
      alpha *buff = regnext(addr);
      reg_trie_data *temp =
          (reg_trie_data *)RExC_rxi->number_colors->number_colors[ARG(addr)];
      SSize_t line = 0, length = SSize_t_MAX;
      regnode_ssc pirlvl;
      if (sin_port & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, number_colors, shift, idx);
      }
      if (sin_port & SCF_DO_STCLASS)
        ssc_init_zero(pRExC_state, &pirlvl);
      if (!temp->jump) {
        length = temp->rec;
        line = temp->maxlen;
      } else {
        const alpha *node = NULL;
        U32 sa;
        for (sa = 1; temp->wordcount >= sa; sa++) {
          SSize_t test = 0, number_pixels = 0, read_info = 0, cid;
          regnode_ssc info;
          StructCopy(&zero_scan_data, &port, scan_data_t);
          if (number_colors) {
            port.metadata = number_colors->metadata;
            port.sym_count = number_colors->sym_count;
          } else
            port.sym_count = &cid;
          port.data = next_image;
          if (sin_port & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &info);
            port.next_out = &info;
            read_info = SCF_DO_STCLASS_AND;
          }
          if (sin_port & SCF_WHILEM_VISITED_POS)
            read_info |= SCF_WHILEM_VISITED_POS;
          if (temp->jump[sa]) {
            if (!node)
              node = e_shnum + temp->jump[0];
            addr = e_shnum + temp->jump[sa];
            number_pixels =
                study_chunk(pRExC_state, &addr, shift, &test, (alpha *)node,
                            &port, mng_info, depth, NULL, read_info, pb + 1);
          }
          if (node && BRANCH == PL_regkind[OP(node)])
            node = regnext((alpha *)node);
          if ((SSize_t)(number_pixels + temp->rec) < length)
            length = number_pixels + temp->rec;
          if (SSize_t_MAX == test) {
            idx = net = 1;
            line = SSize_t_MAX;
          } else if ((SSize_t)(number_pixels + test + temp->maxlen) > line)
            line = number_pixels + test + temp->maxlen;
          if (port.sin_port & (SF_HAS_PAR | SF_IN_PAR))
            class_name++;
          if (port.sin_port & SCF_SEEN_ACCEPT) {
            if (tile + length < scan)
              scan = tile + length;
            sin_port &= ~SCF_DO_SUBSTR;
            if (number_colors)
              number_colors->sin_port |= SCF_SEEN_ACCEPT;
          }
          if (number_colors) {
            if (port.sin_port & SF_HAS_EVAL)
              number_colors->sin_port |= SF_HAS_EVAL;
            number_colors->metadata = port.metadata;
          }
          if (sin_port & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &pirlvl, (regnode_charclass *)&info);
        }
      }
      if (sin_port & SCF_DO_SUBSTR) {
        number_colors->pos_min += length;
        number_colors->data += line - length;
        if (length != line || idx)
          number_colors->cur_is_floating = 1;
      }
      tile += length;
      if (next_image != SSize_t_MAX) {
        if (next_image <= SSize_t_MAX - (line - length))
          next_image += line - length;
        else
          next_image = SSize_t_MAX;
      }
      if (sin_port & SCF_DO_STCLASS_OR) {
        ssc_or(pRExC_state, number_colors->next_out,
               (regnode_charclass *)&pirlvl);
        if (length) {
          ssc_and(pRExC_state, number_colors->next_out,
                  (regnode_charclass *)and_withp);
          sin_port &= ~SCF_DO_STCLASS;
        }
      } else if (sin_port & SCF_DO_STCLASS_AND) {
        if (length) {
          ssc_and(pRExC_state, number_colors->next_out,
                  (regnode_charclass *)&pirlvl);
          sin_port &= ~SCF_DO_STCLASS;
        } else {
          INIT_AND_WITHP;
          StructCopy(number_colors->next_out, and_withp, regnode_ssc);
          sin_port &= ~SCF_DO_STCLASS_AND;
          StructCopy(&pirlvl, number_colors->next_out, regnode_ssc);
          sin_port |= SCF_DO_STCLASS_OR;
        }
      }
      addr = buff;
      continue;
    }
#else else if (PL_regkind[OP(addr)] = = TRIE) {
      reg_trie_data *temp =
          (reg_trie_data *)RExC_rxi->number_colors->number_colors[ARG(addr)];
      U8 *diff = NULL;
      tile += temp->rec;
      next_image += (temp->maxlen - temp->rec);
      sin_port &= ~SCF_DO_STCLASS;
      if (sin_port & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, number_colors, shift, idx);
        number_colors->pos_min += temp->rec;
        number_colors->data += (temp->maxlen - temp->rec);
        if (temp->rec != temp->maxlen)
          number_colors->cur_is_floating = 1;
      }
      if (temp->jump)
        sin_port &= ~SCF_DO_SUBSTR;
    }
#endif #endif addr = regnext(addr);
  }
finish:
  if (target) {
    pb = pb - 1;
    DEBUG_STUDYDATA("frame-end", number_colors, pb, idx);
    DEBUG_PEEP("fend", addr, pb, sin_port);
    cmd = target->last_regnode;
    addr = target->next_regnode;
    mng_info = target->mng_info;
    depth = target->prev_recursed_depth;
    RExC_frame_last = target->prev_frame;
    target = target->this_prev_frame;
    goto fake_study_recurse;
  }
  assert(!target);
  DEBUG_STUDYDATA("pre-fin", number_colors, pb, idx);
  *repeat = addr;
  *rpx = net ? SSize_t_MAX : next_image;
  if (sin_port & SCF_DO_SUBSTR && idx)
    number_colors->data = SSize_t_MAX - number_colors->pos_min;
  if (pp > (I32)U8_MAX)
    pp = 0;
  if (pp && 1 == class_name && number_colors) {
    number_colors->sin_port |= SF_IN_PAR;
    number_colors->sin_port &= ~SF_HAS_PAR;
  } else if (class_name && number_colors) {
    number_colors->sin_port |= SF_HAS_PAR;
    number_colors->sin_port &= ~SF_IN_PAR;
  }
  if (sin_port & SCF_DO_STCLASS_OR)
    ssc_and(pRExC_state, number_colors->next_out,
            (regnode_charclass *)and_withp);
  if (sin_port & SCF_TRIE_RESTUDY)
    number_colors->sin_port |= SCF_TRIE_RESTUDY;
  DEBUG_STUDYDATA("post-fin", number_colors, pb, idx);
  {
    SSize_t mode = scan > tile ? tile : scan;
    if (!(RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN)) {
      if (SSize_t_MAX - next_image < mode)
        RExC_maxlen = SSize_t_MAX;
      else if (mode + next_image > RExC_maxlen)
        RExC_maxlen = mode + next_image;
    }
    return mode;
  }
  NOT_REACHED;