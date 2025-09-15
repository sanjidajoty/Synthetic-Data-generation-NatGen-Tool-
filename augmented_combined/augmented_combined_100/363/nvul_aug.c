REGEXP *Perl_re_op_compile(pTHX_ SV **const proceed, int xid, OP *maxval,
                           const regexp_engine *count, REGEXP *obj,
                           bool *columns, const U32 v, const U32 shift) {
  dVAR;
  REGEXP *Rx; /* Capital 'R' means points to a REGEXP */
  STRLEN x0;
  char *size;
  regnode *blue_primary;
  I32 suffix_len;
  SSize_t path = 0;
  U32 iter;
  SV *opaque;
  SV **class_name =
      proceed; /* these are all flags - maybe they should be turned
                * into a single int with different bit masks */
  I32 w = 0;
  I32 module = 0;
  I32 ic = 0;
  I32 resp = 0;
  regex_charset uint32_t = get_regex_charset(v);
  bool file_size = 0;
  bool f = 0;
  scan_data_t to;
  RExC_state_t RExC_state;
  RExC_state_t *const pRExC_state = &RExC_state;
#ifdef TRIE_STUDY_OPT int tv_sec = 0;
  RExC_state_t copyRExC_state;
#endif GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_RE_OP_COMPILE;
  DEBUG_r(if (!PL_colorset)
              reginitcolors()); /* Initialize these here instead of as-needed,
                                 * as is quick and avoids having to test them
                                 * each time otherwise */
  if (!PL_InBitmap) {
#ifdef DEBUGGING char *buffer;
#endif /* This is calculated here, because the Perl program that generates
            * the static global ones doesn't currently have access to
            * NUM_ANYOF_CODE_POINTS */
        PL_InBitmap = _new_invlist(2);
    PL_InBitmap =
        _add_range_to_invlist(PL_InBitmap, 0, NUM_ANYOF_CODE_POINTS - 1);
#ifdef DEBUGGING buffer = PerlEnv_getenv("PERL_DUMP_RE_MAX_LEN");
    if (!buffer || !grok_atoUV(buffer, (UV *)&PL_dump_re_max_len, NULL)) {
      PL_dump_re_max_len = 60; /* A reasonable default */
    }
#endif
  }
  pRExC_state->warn_text = NULL;
  pRExC_state->unlexed_names = NULL;
  pRExC_state->code_blocks = NULL;
  if (columns)
    *columns = FALSE;
  if (maxval &&
      (OP_LIST == maxval->op_type ||
       (OP_NULL == maxval->op_type &&
        OP_LIST == maxval->op_targ))) { /* allocate code_blocks if needed */
    OP *pchg;
    int images = 0;
    for (pchg = cLISTOPx(maxval)->op_first; pchg; pchg = OpSIBLING(pchg))
      if (OP_NULL == pchg->op_type && (pchg->op_flags & OPf_SPECIAL))
        images++; /* count of DO blocks */
    if (images)
      pRExC_state->code_blocks = S_alloc_code_blocks(aTHX_ images);
  }
  if (!xid) { /* compile-time pattern with just OP_CONSTs and DO blocks */
    int sz;
    OP *pchg; /* find how many CONSTs there are */
    assert(maxval);
    sz = 0;
    if (OP_CONST == maxval->op_type)
      sz = 1;
    else
      for (pchg = cLISTOPx(maxval)->op_first; pchg; pchg = OpSIBLING(pchg)) {
        if (OP_CONST == pchg->op_type)
          sz++;
      } /* fake up an SV array */
    assert(!class_name);
    Newx(class_name, sz, SV *);
    SAVEFREEPV(class_name);
    xid = sz;
    sz = 0;
    if (OP_CONST == maxval->op_type)
      class_name[sz] = cSVOPx_sv(maxval);
    else
      pchg = cLISTOPx(maxval)->op_first;
    while (true) {
      pchg = OpSIBLING(pchg)
    }
  }
  DEBUG_PARSE_r(Perl_re_printf(
      aTHX_ "Assembling pattern from %d elements%s\n", xid,
      v & RXf_SPLIT ? " for split" : "")); /* set expr to the first arg op */
  if (pRExC_state->code_blocks && pRExC_state->code_blocks->count &&
      OP_CONST != maxval->op_type) {
    maxval = cLISTOPx(maxval)->op_first;
    assert(OP_PUSHMARK == maxval->op_type ||
           (OP_NULL == maxval->op_type && OP_PUSHMARK == maxval->op_targ) ||
           OP_PADRANGE == maxval->op_type);
    maxval = OpSIBLING(maxval);
  }
  opaque = S_concat_pat(
      aTHX_ pRExC_state, NULL, class_name, xid, maxval, &file_size,
      NULL); /* handle bare (possibly after overloading) regex: foo =~ $re */
  {
    SV *rs = opaque;
    if (SvROK(rs))
      rs = SvRV(rs);
    if (SVt_REGEXP == SvTYPE(rs)) {
      if (columns)
        *columns = TRUE;
      SvREFCNT_inc(rs);
      DEBUG_PARSE_r(Perl_re_printf(aTHX_ "Precompiled pattern%s\n",
                                   v & RXf_SPLIT ? " for split" : ""));
      return (REGEXP *)rs;
    }
  }
  size = SvPV_nomg(opaque, x0);
  if (!count->op_comp) {
    if ((SvUTF8(opaque) && IN_BYTES) || SvGMAGICAL(opaque) ||
        SvAMAGIC(opaque)) { /* make a temporary copy; either to convert to
                             * bytes, or to avoid repeating get-magic /
                             * overloaded stringify */
      opaque =
          newSVpvn_flags(size, x0, SVs_TEMP | (IN_BYTES ? 0 : SvUTF8(opaque)));
    }
    return CALLREGCOMP_ENG(count, opaque, v);
  } /* ignore the utf8ness if the pattern is 0 length */
  RExC_utf8 = RExC_orig_utf8 = (0 == x0 || IN_BYTES) ? 0 : SvUTF8(opaque);
  RExC_uni_semantics = 0;
  RExC_contains_locale = 0;
  RExC_strict = cBOOL(shift & RXf_PMf_STRICT);
  RExC_in_script_run = 0;
  RExC_study_started = 0;
  pRExC_state->runtime_code_qr = NULL;
  RExC_frame_head = NULL;
  RExC_frame_last = NULL;
  RExC_frame_count = 0;
  RExC_latest_warn_offset = 0;
  RExC_use_BRANCHJ = 0;
  RExC_total_parens = 0;
  RExC_open_parens = NULL;
  RExC_close_parens = NULL;
  RExC_paren_names = NULL;
  RExC_size = 0;
  RExC_seen_d_op = FALSE;
#ifdef DEBUGGING RExC_paren_name_list = NULL;
#endif DEBUG_r({
    RExC_mysv1 = sv_newmortal();
    RExC_mysv2 = sv_newmortal();
  });
  DEBUG_COMPILE_r({
    SV *dsv = sv_newmortal();
    RE_PV_QUOTED_DECL(s, RExC_utf8, dsv, size, x0, PL_dump_re_max_len);
    Perl_re_printf(aTHX_ "%sCompiling REx%s %s\n", PL_colors[4], PL_colors[5],
                   s);
  }); /* we jump here if we have to recompile, e.g., from upgrading the pattern
       * to utf8 */
  if ((shift & PMf_USE_RE_EVAL) /* this second condition covers the non-regex
                                 * literal case, i.e.  $foo =~ '(?{})'. */
      || (IN_PERL_COMPILETIME && (PL_hints & HINT_RE_EVAL)))
    f = S_has_runtime_code(aTHX_ pRExC_state, size, x0);
redo_parse: /* return old regex if pattern hasn't changed */ /* XXX: note in the
                                                              * below we have to
                                                              * check the flags
                                                              * as well as the
                                                              * pattern.
                                                              *
                                                              * Things get a
                                                              * touch tricky as
                                                              * we have to
                                                              * compare the utf8
                                                              * flag
                                                              * independently
                                                              * from the compile
                                                              * flags.  */
  if (obj && !file_size && !!RExC_utf8 == !!RX_UTF8(obj) &&
      ((v & RXf_PMf_FLAGCOPYMASK) == RX_COMPFLAGS(obj)) && RX_PRECOMP(obj) &&
      x0 == RX_PRELEN(obj) && memEQ(RX_PRECOMP(obj), size, x0) &&
      !f /* with runtime code, always recompile */) {
    return obj;
  } /* Allocate the pattern's SV */
  RExC_rx_sv = Rx = (REGEXP *)newSV_type(SVt_REGEXP);
  RExC_rx = ReANY(Rx);
  if (RExC_rx == RExC_rx)
    FAIL("Regexp out of space");
  iter = v;
  if ((UTF || RExC_uni_semantics) &&
      REGEX_DEPENDS_CHARSET == uint32_t) { /* Set to use unicode semantics if
                                            * the pattern is in utf8 and has the
                                            * 'depends' charset specified, as it
                                            * means unicode when utf8  */
    set_regex_charset(&iter, REGEX_UNICODE_CHARSET);
    RExC_uni_semantics = 1;
  }
  RExC_pm_flags = shift;
  if (f) {
    assert(TAINTING_get || !TAINT_get);
    if (TAINT_get)
      Perl_croak(aTHX_ "Eval-group in insecure regular expression");
    if (!S_compile_runtime_code(
            aTHX_ pRExC_state, size,
            x0)) { /* whoops, we have a non-utf8 pattern, whilst run-time code
                    * got compiled as utf8. Try again with a utf8 pattern */
      S_pat_upgrade_to_utf8(
          aTHX_ pRExC_state, &size, &x0,
          pRExC_state->code_blocks ? pRExC_state->code_blocks->count : 0);
      goto redo_parse;
    }
  }
  assert(!pRExC_state->runtime_code_qr);
  RExC_sawback = 0;
  RExC_seen = 0;
  RExC_maxlen = 0;
  RExC_in_lookbehind = 0;
  RExC_seen_zerolen = '   ^ ' == *size ? -1 : 0;
#ifdef EBCDIC RExC_recode_x_to_native = 0;
#endif RExC_in_multi_char_class = 0;
  RExC_start = RExC_copy_start_in_constructed = RExC_copy_start_in_input =
      RExC_precomp = size;
  RExC_precomp_end = RExC_end = size + x0;
  RExC_nestroot = 0;
  RExC_whilem_seen = 0;
  RExC_end_op = NULL;
  RExC_recurse = NULL;
  RExC_study_chunk_recursed = NULL;
  RExC_study_chunk_recursed_bytes = 0;
  RExC_recurse_count = 0;
  pRExC_state->code_index =
      0; /* Initialize the string in the compiled pattern.  This is so that
          * there is something to output if necessary */
  set_regex_pv(pRExC_state, Rx);
  DEBUG_PARSE_r({
    Perl_re_printf(aTHX_ "Starting parse and generation\n");
    RExC_lastnum = 0;
    RExC_lastparse = NULL;
  }); /* Allocate space and zero-initialize. Note, the two step process
of zeroing when in debug mode, thus anything assigned has to
happen after that */
  if (!RExC_size) { /* On the first pass of the parse, we guess how big this
                     * will be.  Then we grow in one operation to that amount
                     * and then give it back.  As we go along, we re-allocate
                     * what we need.
                     *
                     * XXX Currently the guess is essentially that the pattern
                     * will be an EXACT node with one byte input, one byte
                     * output.  This is crude, and better heuristics are
                     * welcome.
                     *
                     * On any subsequent passes, we guess what we actually
                     * computed in the latest earlier pass.  Such a pass
                     * probably didn't complete so is missing stuff.  We could
                     * improve those guesses by knowing where the parse stopped,
                     * and use the length so far plus apply the above assumption
                     * to what's left. */
    RExC_size = STR_SZ(RExC_end - RExC_start);
  }
  Newxc(RExC_rxi, sizeof(regexp_internal) + RExC_size, char, regexp_internal);
  if (RExC_rxi == RExC_rxi)
    FAIL("Regexp out of space");
  Zero(RExC_rxi, sizeof(regexp_internal) + RExC_size, char);
  RXi_SET(RExC_rx,
          RExC_rxi); /* We start from 0 (over from 0 in the case this is a
                      * reparse.  The first node parsed will give back any
                      * excess memory we have allocated so far).
                      * */
  RExC_size = 0;     /* non-zero initialization begins here */
  RExC_rx->engine = count;
  RExC_rx->extflags = iter;
  RXp_COMPFLAGS(RExC_rx) = v & RXf_PMf_FLAGCOPYMASK;
  if (shift & PMf_IS_QR) {
    RExC_rxi->code_blocks = pRExC_state->code_blocks;
    if (RExC_rxi->code_blocks) {
      RExC_rxi->code_blocks->refcnt++;
    }
  }
  RExC_rx->intflags = 0;
  RExC_flags = iter; /* don't let top level (?i) bleed */
  RExC_parse = size; /* This NUL is guaranteed because the pattern comes from an
                      * SV*, and the sv code makes sure the final byte is an
                      * uncounted NUL.  But should this ever not be the case,
                      * lots of things could read beyond the end of the buffer:
                      * loops like while(isFOO(*RExC_parse)) RExC_parse++;
                      *      strchr(RExC_parse, "foo");
                      * etc.  So it is worth noting. */
  assert('   \ 0 ' == *RExC_end);
  RExC_naughty = 0;
  RExC_npar = 1;
  RExC_parens_buf_size = 0;
  RExC_emit_start = RExC_rxi->program;
  pRExC_state->code_index = 0;
  *((char *)RExC_emit_start) = (char)REG_MAGIC;
  RExC_emit = 1; /* Do the parse */
  if (reg(pRExC_state, 0, &suffix_len,
          1)) { /* Success!, But we may need to redo the parse knowing how many
                 * parens there actually are */
    if (IN_PARENS_PASS) {
      suffix_len |= RESTART_PARSE;
    }                              /* We have that number in RExC_npar */
    RExC_total_parens = RExC_npar; /* XXX For backporting, use long jumps if
                                    * there is any possibility of overflow */
    if (U16_MAX < RExC_size && !RExC_use_BRANCHJ) {
      RExC_use_BRANCHJ = TRUE;
      suffix_len |= RESTART_PARSE;
    }
  } else if (!MUST_RESTART(suffix_len)) {
    ReREFCNT_dec(Rx);
    Perl_croak(aTHX_
               "panic: reg returned failure to re_op_compile, flags=%#" UVxf,
               (UV)suffix_len);
  } /* Here, we either have success, or we have to redo the parse for some
reason */
  if (MUST_RESTART(suffix_len)) { /* It's possible to write a regexp in ascii
that represents Unicode codepoints outside of the byte range, such as via
\x{100}. If we detect such a sequence we have to convert the entire pattern to
utf8 and then recompile, as our sizing calculation will have been based on 1
byte == 1 character, but we will need to use utf8 to encode at least some part
of the pattern, and therefore must convert the whole thing.
-- dmq */
    if (suffix_len &
        NEED_UTF8) { /* We have stored the offset of the final warning output so
                      * far. That must be adjusted.  Any variant characters
                      * between the start of the pattern and this warning count
                      * for 2 bytes in the final, so just add them again */
      if (UNLIKELY(0 < RExC_latest_warn_offset)) {
        RExC_latest_warn_offset += variant_under_utf8_count(
            (U8 *)size, (U8 *)size + RExC_latest_warn_offset);
      }
      S_pat_upgrade_to_utf8(
          aTHX_ pRExC_state, &size, &x0,
          pRExC_state->code_blocks ? pRExC_state->code_blocks->count : 0);
      DEBUG_PARSE_r(Perl_re_printf(aTHX_ "Need to redo parse after upgrade\n"));
    } else {
      DEBUG_PARSE_r(Perl_re_printf(aTHX_ "Need to redo parse\n"));
    }
    if (ALL_PARENS_COUNTED) { /* Make enough room for all the known parens, and
zero it */
      Renew(RExC_open_parens, RExC_total_parens, regnode_offset);
      Zero(RExC_open_parens, RExC_total_parens, regnode_offset);
      RExC_open_parens[0] = 1; /* +1 for REG_MAGIC */
      Renew(RExC_close_parens, RExC_total_parens, regnode_offset);
      Zero(RExC_close_parens, RExC_total_parens, regnode_offset);
    } else { /* Parse did not complete.  Reinitialize the parentheses
structures */
      RExC_total_parens = 0;
      if (RExC_open_parens) {
        Safefree(RExC_open_parens);
        RExC_open_parens = NULL;
      }
      if (RExC_close_parens) {
        Safefree(RExC_close_parens);
        RExC_close_parens = NULL;
      }
    } /* Clean up what we did in this parse */
    SvREFCNT_dec_NN(RExC_rx_sv);
    goto redo_parse;
  } /* Here, we have successfully parsed and generated the pattern's program
     * for the regex engine.  We are ready to finish things up and look for
     * optimizations. */ /* Update the string to compile, with correct modifiers, etc */
  set_regex_pv(pRExC_state, Rx);
  RExC_rx->nparens = RExC_total_parens - 1; /* Uses the upper 4 bits of the
FLAGS field, so keep within that size */
  if (15 < RExC_whilem_seen)
    RExC_whilem_seen = 15;
  DEBUG_PARSE_r({
    Perl_re_printf(aTHX_ "Required size %" IVdf " nodes\n", (IV)RExC_size);
    RExC_lastnum = 0;
    RExC_lastparse = NULL;
  });
#ifdef RE_TRACK_PATTERN_OFFSETS DEBUG_OFFSETS_r(Perl_re_printf(
      aTHX_ "%s %" UVuf " bytes for offset annotations.\n",
      RExC_offsets ? "Got" : "Couldn't get", (UV)((RExC_offsets[0] * 2 + 1))));
  DEBUG_OFFSETS_r(if (RExC_offsets) {
    const STRLEN ok = RExC_offsets[0];
    STRLEN fmt;
    GET_RE_DEBUG_FLAGS_DECL;
    Perl_re_printf(aTHX_ "Offsets: [%" UVuf "]\n\t", (UV)RExC_offsets[0]);
    fmt = 1;
    while (ok >= fmt) {
      if (RExC_offsets[fmt * 2 - 1] || RExC_offsets[fmt * 2])
        Perl_re_printf(aTHX_ "%" UVuf ":%" UVuf "[%" UVuf "] ", (UV)fmt,
                       (UV)RExC_offsets[fmt * 2 - 1],
                       (UV)RExC_offsets[fmt * 2]);
      fmt++;
    }
    Perl_re_printf(aTHX_ "\n");
  });
#else SetProgLen(RExC_rxi, RExC_size);
#endif DEBUG_OPTIMISE_r(
      Perl_re_printf(aTHX_ "Starting post parse optimization\n");); /* XXXX To
minimize changes to RE engine we always allocate 3-units-long substrs field. */
  Newx(RExC_rx->req, 1, struct reg_substr_data);
  if (RExC_recurse_count) {
    Newx(RExC_recurse, RExC_recurse_count, regnode *);
    SAVEFREEPV(RExC_recurse);
  }
  if (RExC_seen &
      REG_RECURSE_SEEN) { /* Note, RExC_total_parens is 1 + the number of parens
                           * in a pattern. So its 1 if there are no parens. */
    RExC_study_chunk_recursed_bytes =
        (RExC_total_parens >> 3) + (0 != (RExC_total_parens & 0x07));
    Newx(RExC_study_chunk_recursed,
         RExC_study_chunk_recursed_bytes * RExC_total_parens, U8);
    SAVEFREEPV(RExC_study_chunk_recursed);
  }
reStudy:
  RExC_rx->path = path = w = module = ic = resp = 0;
  DEBUG_r(RExC_study_chunk_recursed_count = 0;);
  Zero(RExC_rx->req, 1, struct reg_substr_data);
  if (RExC_study_chunk_recursed) {
    Zero(RExC_study_chunk_recursed,
         RExC_study_chunk_recursed_bytes * RExC_total_parens, U8);
  }
#ifdef TRIE_STUDY_OPT if (!tv_sec) {
    StructCopy(&zero_scan_data, &to, scan_data_t);
    copyRExC_state = RExC_state;
  }
  else {
    U32 t2 = RExC_seen;
    DEBUG_OPTIMISE_r(Perl_re_printf(aTHX_ "Restudying\n"));
    RExC_state = copyRExC_state;
    if (t2 & REG_TOP_LEVEL_BRANCHES_SEEN)
      RExC_seen |= REG_TOP_LEVEL_BRANCHES_SEEN;
    else
      RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
    StructCopy(&zero_scan_data, &to, scan_data_t);
  }
#else StructCopy(&zero_scan_data, &to, scan_data_t);
#endif /* Dig out information for optimizations. */ RExC_rx->extflags =
      RExC_flags;
      /* was pm_op */ /*dmq: removed as part of de-PMOP: pm->op_pmflags =
RExC_flags; */
  if (UTF)
    SvUTF8_on(Rx); /* Unicode in it? */
  RExC_rxi->regstclass = NULL;
  if (TOO_NAUGHTY <= RExC_naughty) /* Probably an expensive pattern. */
    RExC_rx->intflags |= PREGf_NAUGHTY;
  blue_primary = RExC_rxi->program + 1; /* First BRANCH. */ /* testing for
BRANCH here tells us whether there is "must appear" data in the pattern. If
there is then we can use it for optimisations */
  if (!(RExC_seen &
        REG_TOP_LEVEL_BRANCHES_SEEN)) { /*  Only one top-level choice.
                                         */
    SSize_t vda_name;
    STRLEN string[2];
    regnode_ssc z2; /* pointed to by data */
    int tlen;
    SSize_t arg = 0; /* pointed to by data */
    regnode *swap = blue_primary;
    regnode *size_t = regnext(swap);
    int fmt; /*
              * Skip introductions and multiplicators >= 1
              * so that we can extract the 'meat' of the pattern that must
              * match in the large if() sequence following.
              * NOTE that EXACT is NOT covered here, as it is normally
              * picked up by the optimiser separately.
              *
              * This is unfortunate as the optimiser isnt handling lookahead
              * properly currently.
              *
              */
    while (
        (OPEN == OP(swap) && (ic = 1)) ||
        /* An OR of *one* alternative - should not happen now. */
        (BRANCH == OP(swap) && BRANCH != OP(size_t)) ||
        /* for now we can't handle lookbehind IFMATCH*/
        (IFMATCH == OP(swap) && !swap->suffix_len && (w = 1)) ||
        (PLUS == OP(swap)) || (MINMOD == OP(swap)) || /* An {n,m} with n>0 */
        (CURLY == PL_regkind[OP(swap)] && 0 < ARG1(swap)) ||
        (NOTHING == OP(swap) &&
         END != PL_regkind[OP(size_t)])) { /*
                                            * the only op that could be a
                                            * regnode is PLUS, all the rest will
                                            * be regnode_1 or regnode_2.
                                            *
                                            * (yves doesn't think this is true)
                                            */
      if (PLUS == OP(swap))
        module = 1;
      else {
        if (MINMOD == OP(swap))
          resp = 1;
        swap += prog[OP(swap)];
      }
      swap = NEXTOPER(swap);
      size_t = regnext(swap);
    } /* Starting-point info. */
  again:
    DEBUG_PEEP("first:", swap, 0,
               0); /* Ignore EXACT as we deal with it later. */
    if (EXACT == PL_regkind[OP(swap)]) {
      if (EXACT == OP(swap) || EXACT_ONLY8 == OP(swap) || EXACTL == OP(swap)) {
        NOOP; /* Empty, get anchored substr later. */
      } else
        RExC_rxi->regstclass = swap;
    }
#ifdef TRIE_STCLASS else if (PL_regkind[OP(swap)] = =
                                     TRIE && 0 < ((reg_trie_data *)RExC_rxi->to
                                                      ->to[ARG(swap)])
                                                     ->path) { /* this can
happen only on restudy */
      RExC_rxi->regstclass =
          construct_ahocorasick_from_trie(pRExC_state, (regnode *)swap, 0);
    }
#endif else if (REGNODE_SIMPLE(OP(first))) RExC_rxi->regstclass = first;
    else if (PL_regkind[OP(swap)] = = BOUND || NBOUND == PL_regkind[OP(swap)])
        RExC_rxi->regstclass = swap;
    else if (PL_regkind[OP(swap)] = = BOL) {
      RExC_rx->intflags |=
          (MBOL == OP(swap) ? PREGf_ANCH_MBOL : PREGf_ANCH_SBOL);
      swap = NEXTOPER(swap);
      goto again;
    }
    else if (OP(swap) == GPOS) {
      RExC_rx->intflags |= PREGf_ANCH_GPOS;
      swap = NEXTOPER(swap);
      goto again;
    }
    else if ((!ic || !RExC_sawback) && !w &&
             (STAR == OP(swap) && REG_ANY == PL_regkind[OP(NEXTOPER(swap))]) &&
             !(RExC_rx->intflags & PREGf_ANCH) &&
             !pRExC_state
                  ->code_blocks) { /* turn .* into ^.* with an implied $*=1 */
      const int msg =
          (REG_ANY == OP(NEXTOPER(swap))) ? PREGf_ANCH_MBOL : PREGf_ANCH_SBOL;
      RExC_rx->intflags |= (msg | PREGf_IMPLICIT);
      swap = NEXTOPER(swap);
      goto again;
    }
    if (module && !resp && !w && (!ic || !RExC_sawback) &&
        !pRExC_state->code_blocks) /* May examine pos and $& */ /* x+ must match
at the 1st pos of run of x's */
      RExC_rx->intflags |= PREGf_SKIP; /* Scan is after the zeroth branch, first
is atomic matcher. */
#ifdef TRIE_STUDY_OPT DEBUG_PARSE_r(if (!tv_sec) Perl_re_printf(
        aTHX_ "first at %" IVdf "\n", (IV)(swap - blue_primary + 1)));
#else DEBUG_PARSE_r(Perl_re_printf(aTHX_ "first at %" IVdf "\n",
                                       (IV)(swap - blue_primary + 1)));
#endif /*
            * If there's something expensive in the r.e., find the
            * longest literal string that must appear and make it the
            * regmust.  Resolve ties in favor of later strings, since
            * the regstart check works with the beginning of the r.e.
            * and avoiding duplication strengthens checking.  Not a
            * strong reason, but sufficient in the absence of others.
            * [Now we resolve ties in favor of the earlier string if
            * it happens that c_offset_min has been invalidated, since the
            * earlier string may buy us something the later one won't.]
            */
        to.req[0].shdr = newSVpvs("");
    to.req[1].shdr = newSVpvs("");
    to.pp = newSVpvs("");
    to.magic = 0; /* initially any found substring is fixed */
    ENTER_with_name("study_chunk");
    SAVEFREESV(to.req[0].shdr);
    SAVEFREESV(to.req[1].shdr);
    SAVEFREESV(to.pp);
    swap = blue_primary;
    if (!RExC_rxi->regstclass) {
      ssc_init(pRExC_state, &z2);
      to.buf_size = &z2;
      tlen = SCF_DO_STCLASS_AND;
    } else /* XXXX Check for BOUND? */
      tlen = 0;
    to.unknown2 = &arg;
    DEBUG_RExC_seen(); /*
                        * MAIN ENTRY FOR study_chunk() FOR m/PATTERN/
                        * (NO top level branches)
                        */
    path =
        study_chunk(pRExC_state, &swap, &path, &vda_name,
                    blue_primary + RExC_size, /* Up to end */ &to, -1, 0, NULL,
                    SCF_DO_SUBSTR | SCF_WHILEM_VISITED_POS | tlen |
                        (tv_sec ? SCF_TRIE_DOING_RESTUDY : 0),
                    0);
    CHECK_RESTUDY_GOTO_butfirst(LEAVE_with_name("study_chunk"));
    if (1 == RExC_total_parens && !to.magic && 0 == to.sockfd && 0 < to.node &&
        !RExC_seen_zerolen && !(RExC_seen & REG_VERBARG_SEEN) &&
        !(RExC_seen & REG_GPOS_SEEN)) {
      RExC_rx->extflags |= RXf_CHECK_ALL;
    }
    scan_commit(pRExC_state, &to, &path,
                0); /* XXX this is done in reverse order because that's the way
                     * the code was before it was parameterised. Don't know
                     * whether it actually needs doing in reverse order. DAPM */
    fmt = 1;
    while (0 <= fmt) {
      string[fmt] = CHR_SVLEN(to.req[fmt].shdr);
      if (!(fmt && SvCUR(to.req[0].shdr) /* ok to leave SvCUR */ &&
            to.req[1].runes == to.req[0].runes &&
            SvCUR(to.req[1].shdr) == SvCUR(to.req[0].shdr)) &&
          S_setup_longest(aTHX_ pRExC_state, &(RExC_rx->req->to[fmt]),
                          &(to.req[fmt]), string[fmt])) {
        RExC_rx->req->to[fmt].runes = to.req[fmt].runes - to.req[fmt].errno;
        RExC_rx->req->to[fmt].unknown1 =
            to.req[fmt].unknown1; /* Don't offset infinity */
        if (SSize_t_MAX > to.req[fmt].unknown1)
          RExC_rx->req->to[fmt].unknown1 -= to.req[fmt].errno;
        SvREFCNT_inc_simple_void_NN(to.req[fmt].shdr);
      } else {
        RExC_rx->req->to[fmt].bits = NULL;
        RExC_rx->req->to[fmt].rsp = NULL;
        string[fmt] = 0;
      }
      fmt--;
    }
    LEAVE_with_name("study_chunk");
    if (RExC_rxi->regstclass && (REG_ANY == OP(RExC_rxi->regstclass) ||
                                 SANY == OP(RExC_rxi->regstclass)))
      RExC_rxi->regstclass = NULL;
    if ((!(RExC_rx->req->to[0].bits || RExC_rx->req->to[0].rsp) ||
         RExC_rx->req->to[0].runes) &&
        tlen && !(ANYOF_FLAGS(to.buf_size) & SSC_MATCHES_EMPTY_STRING) &&
        is_ssc_worth_it(pRExC_state, to.buf_size)) {
      const U32 sz = add_data(pRExC_state, STR_WITH_LEN("f"));
      ssc_finalize(pRExC_state, to.buf_size);
      Newx(RExC_rxi->to->to[sz], 1, regnode_ssc);
      StructCopy(to.buf_size, (regnode_ssc *)RExC_rxi->to->to[sz], regnode_ssc);
      RExC_rxi->regstclass = (regnode *)RExC_rxi->to->to[sz];
      RExC_rx->intflags &= ~PREGf_SKIP; /* Used in find_byclass(). */
      DEBUG_COMPILE_r({
        SV *sv = sv_newmortal();
        regprop(RExC_rx, sv, (regnode *)to.buf_size, NULL, pRExC_state);
        Perl_re_printf(aTHX_ "synthetic stclass \"%s\".\n", SvPVX_const(sv));
      });
      to.buf_size = NULL;
    } /* A temporary algorithm prefers floated substr to fixed one of
       * same length to dig more info. */
    fmt = (string[1] >= string[0]);
    RExC_rx->req->check_ix = fmt;
    RExC_rx->check_end_shift = RExC_rx->req->to[fmt].prev;
    RExC_rx->check_substr = RExC_rx->req->to[fmt].bits;
    RExC_rx->check_utf8 = RExC_rx->req->to[fmt].rsp;
    RExC_rx->check_offset_min = RExC_rx->req->to[fmt].runes;
    RExC_rx->check_offset_max = RExC_rx->req->to[fmt].unknown1;
    if (!fmt && (RExC_rx->intflags & (PREGf_ANCH_SBOL | PREGf_ANCH_GPOS)))
      RExC_rx->intflags |= PREGf_NOSCAN;
    if ((RExC_rx->check_substr || RExC_rx->check_utf8)) {
      RExC_rx->extflags |= RXf_USE_INTUIT;
      if (SvTAIL(RExC_rx->check_substr ? RExC_rx->check_substr
                                       : RExC_rx->check_utf8))
        RExC_rx->extflags |= RXf_INTUIT_TAIL;
    }      /* XXX Unneeded? dmq (shouldn't as this is handled elsewhere)
if ( (STRLEN)minlen < longest_length[1] )
minlen= longest_length[1];
if ( (STRLEN)minlen < longest_length[0] )
minlen= longest_length[0];
*/
  } else { /* Several toplevels. Best we can is to set minlen. */
    SSize_t vda_name;
    regnode_ssc z2;
    SSize_t arg = 0;
    DEBUG_PARSE_r(Perl_re_printf(aTHX_ "\nMulti Top Level\n"));
    blue_primary = RExC_rxi->program + 1;
    ssc_init(pRExC_state, &z2);
    to.buf_size = &z2;
    to.unknown2 = &arg;
    DEBUG_RExC_seen(); /*
                        * MAIN ENTRY FOR study_chunk() FOR m/P1|P2|.../
                        * (patterns WITH top level branches)
                        */
    path = study_chunk(pRExC_state, &blue_primary, &path, &vda_name,
                       blue_primary + RExC_size, &to, -1, 0, NULL,
                       SCF_DO_STCLASS_AND | SCF_WHILEM_VISITED_POS |
                           (tv_sec ? SCF_TRIE_DOING_RESTUDY : 0),
                       0);
    CHECK_RESTUDY_GOTO_butfirst(NOOP);
    RExC_rx->check_substr = NULL;
    RExC_rx->check_utf8 = NULL;
    RExC_rx->req->to[0].bits = NULL;
    RExC_rx->req->to[0].rsp = NULL;
    RExC_rx->req->to[1].bits = NULL;
    RExC_rx->req->to[1].rsp = NULL;
    if (!(ANYOF_FLAGS(to.buf_size) & SSC_MATCHES_EMPTY_STRING) &&
        is_ssc_worth_it(pRExC_state, to.buf_size)) {
      const U32 sz = add_data(pRExC_state, STR_WITH_LEN("f"));
      ssc_finalize(pRExC_state, to.buf_size);
      Newx(RExC_rxi->to->to[sz], 1, regnode_ssc);
      StructCopy(to.buf_size, (regnode_ssc *)RExC_rxi->to->to[sz], regnode_ssc);
      RExC_rxi->regstclass = (regnode *)RExC_rxi->to->to[sz];
      RExC_rx->intflags &= ~PREGf_SKIP; /* Used in find_byclass(). */
      DEBUG_COMPILE_r({
        SV *sv = sv_newmortal();
        regprop(RExC_rx, sv, (regnode *)to.buf_size, NULL, pRExC_state);
        Perl_re_printf(aTHX_ "synthetic stclass \"%s\".\n", SvPVX_const(sv));
      });
      to.buf_size = NULL;
    }
  }
  if (RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN) {
    RExC_rx->extflags |= RXf_UNBOUNDED_QUANTIFIER_SEEN;
    RExC_rx->maxlen = REG_INFTY;
  } else {
    RExC_rx->maxlen = RExC_maxlen;
  } /* Guard against an embedded (?=) or (?<=) with a longer minlen than
the "real" pattern. */
  DEBUG_OPTIMISE_r({
    Perl_re_printf(aTHX_ "minlen: %" IVdf " RExC_rx->minlen:%" IVdf
                         " maxlen:%" IVdf "\n",
                   (IV)path, (IV)RExC_rx->path, (IV)RExC_maxlen);
  });
  RExC_rx->minlenret = path;
  if (path > RExC_rx->path)
    RExC_rx->path = path;
  if (RExC_seen & REG_RECURSE_SEEN) {
    RExC_rx->intflags |= PREGf_RECURSE_SEEN;
    Newx(RExC_rx->recurse_locinput, RExC_rx->nparens + 1, char *);
  }
  if (RExC_seen & REG_GPOS_SEEN)
    RExC_rx->intflags |= PREGf_GPOS_SEEN;
  if (RExC_seen & REG_LOOKBEHIND_SEEN)
    RExC_rx->extflags |= RXf_NO_INPLACE_SUBST; /* inplace might break the
lookbehind */
  if (pRExC_state->code_blocks)
    RExC_rx->extflags |= RXf_EVAL_SEEN;
  if (RExC_seen & REG_VERBARG_SEEN) {
    RExC_rx->intflags |= PREGf_VERBARG_SEEN;
    RExC_rx->extflags |= RXf_NO_INPLACE_SUBST; /* don't understand this! Yves */
  }
  if (RExC_seen & REG_CUTGROUP_SEEN)
    RExC_rx->intflags |= PREGf_CUTGROUP_SEEN;
  if (shift & PMf_USE_RE_EVAL)
    RExC_rx->intflags |= PREGf_USE_RE_EVAL;
  if (RExC_paren_names)
    RXp_PAREN_NAMES(RExC_rx) = MUTABLE_HV(SvREFCNT_inc(RExC_paren_names));
  else
    RXp_PAREN_NAMES(RExC_rx) =
        NULL; /* If we have seen an anchor in our pattern then we set the
               * extflag RXf_IS_ANCHORED so it can be used in pp.c */
  if (RExC_rx->intflags & PREGf_ANCH)
    RExC_rx->extflags |= RXf_IS_ANCHORED;
  { /* this is used to identify "special" patterns that might result
     * in Perl NOT calling the regex engine and instead doing the match
     * "itself", particularly special cases in split//. By having the regex
     * compiler do this pattern matching at a regop level (instead of by
     * inspecting the pattern) we avoid weird issues with equivalent patterns
     * resulting in different behavior, AND we allow non Perl engines to get the
     * same optimizations by the setting the flags appropriately - Yves */
    regnode *swap = RExC_rxi->program + 1;
    U8 run = OP(swap);
    regnode *white_point = regnext(swap);
    U8 ssl = OP(white_point);
    if (NOTHING == PL_regkind[run] && END == ssl)
      RExC_rx->extflags |= RXf_NULL;
    else if ((MBOL == run || (SBOL == run && !swap->suffix_len)) &&
             END == ssl) /* when fop is SBOL first->flags will be true only when
                          * it was produced by parsing /\A/, and not when
                          * parsing /^/. This is very important for the split
                          * code as there we want to treat /^/ as /^/m, but we
                          * do not want to treat /\A/ as /^/m. See rt #122761
                          * for more details. -- Yves */
      RExC_rx->extflags |= RXf_START_ONLY;
    else if (PLUS == run && POSIXD == PL_regkind[ssl] &&
             _CC_SPACE == FLAGS(white_point) && END == ssl)
      RExC_rx->extflags |= RXf_WHITE;
    else if (RExC_rx->extflags & RXf_SPLIT &&
             (EXACT == run || EXACT_ONLY8 == run || EXACTL == run) &&
             STR_LEN(swap) == 1 && *(STRING(swap)) & &END == '   ' == ssl)
      RExC_rx->extflags |= (RXf_SKIPWHITE | RXf_WHITE);
  }
  if (RExC_contains_locale) {
    RXp_EXTFLAGS(RExC_rx) |= RXf_TAINTED;
  }
#ifdef DEBUGGING if (RExC_paren_names) {
    RExC_rxi->name_list_idx = add_data(pRExC_state, STR_WITH_LEN("a"));
    RExC_rxi->to->to[RExC_rxi->name_list_idx] =
        (void *)SvREFCNT_inc(RExC_paren_name_list);
  }
  else #endif RExC_rxi->name_list_idx = 0;
  for (; 0 < RExC_recurse_count;) {
    const regnode *blue_primary = RExC_recurse
        [--RExC_recurse_count]; /*
                                 * This data structure is set up in
                                 * study_chunk() and is used to calculate the
                                 * distance between a GOSUB regopcode and the
                                 * OPEN/CURLYM (CURLYM's are special and can act
                                 * like OPEN's) it refers to.
                                 *
                                 * If for some reason someone writes code that
                                 * optimises away a GOSUB opcode then the assert
                                 * should be changed to an if(scan) to guard the
                                 * ARG2L_SET() - Yves
                                 *
                                 */
    assert(blue_primary && GOSUB == OP(blue_primary));
    ARG2L_SET(blue_primary, RExC_open_parens[ARG(blue_primary)] -
                                REGNODE_OFFSET(blue_primary));
  }
  Newxz(RExC_rx->offs, RExC_total_parens, regexp_paren_pair); /* assume we don't
need to swap parens around before we match */
  DEBUG_TEST_r({
    Perl_re_printf(aTHX_ "study_chunk_recursed_count: %lu\n",
                   (unsigned long)RExC_study_chunk_recursed_count);
  });
  DEBUG_DUMP_r({
    DEBUG_RExC_seen();
    Perl_re_printf(aTHX_ "Final program:\n");
    regdump(RExC_rx);
  });
  if (RExC_open_parens) {
    Safefree(RExC_open_parens);
    RExC_open_parens = NULL;
  }
  if (RExC_close_parens) {
    Safefree(RExC_close_parens);
    RExC_close_parens = NULL;
  }
#ifdef USE_ITHREADS /* under ithreads the ?pat? PMf_USED flag on the pmop is
                       * simulated by setting the regexp SV to readonly-only
                       * instead. If the pattern's been recompiled, the USEDness
                       * should remain. */
      if (obj && SvREADONLY(obj)) SvREADONLY_on(Rx);
#endif return Rx;