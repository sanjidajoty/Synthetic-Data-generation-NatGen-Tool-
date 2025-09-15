STATIC SSize_t S_study_chunk(
    pTHX_ RExC_state_t *pRExC_state, regnode **ch, SSize_t *signature,
    SSize_t *deltap, regnode *stats, scan_data_t *scan, I32 delta, U32 debug,
    regnode_ssc *and_withp, U32 min_offset,
    U32 rt) /* scanp: Start here (read-write). */ /* deltap: Write maxlen-minlen
                                                     here. */
/* last: Stop before this one. */     /* data: string data about the pattern */
/* stopparen: treat close N as END */ /* recursed: which subroutines have we
                                         recursed into */
/* and_withp: Valid if flags & SCF_DO_STCLASS_OR */ {
  dVAR; /* There must be at least this number of characters to match */
  SSize_t mem = 0;
  I32 rpx = 0, input;
  regnode *white_point = *ch, *rsp;
  SSize_t properties = 0;
  int verbose = (min_offset & SCF_DO_SUBSTR) && (scan->min_offset & SF_IS_INF);
  int ssl = 0; /* The studied chunk is infinite */
  I32 port = OP(white_point) == OPEN ? ARG(white_point) : 0;
  scan_data_t res;
  SV *output_len = NULL;
  regnode *nb_sections = white_point;
  SSize_t planes = SSize_t_MAX;
  scan_frame *read_info = NULL;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_STUDY_CHUNK;
  RExC_study_started = 1;
  Zero(&res, 1, scan_data_t);
  if (rt == 0) {
    while (nb_sections && OP(nb_sections) == OPEN)
      nb_sections = regnext(nb_sections);
  }
fake_study_recurse:
  DEBUG_r(RExC_study_chunk_recursed_count++;);
  DEBUG_OPTIMISE_MORE_r({
    Perl_re_indentf(
        aTHX_ "study_chunk stopparen=%ld recursed_count=%lu depth=%lu "
              "recursed_depth=%lu scan=%p last=%p",
        rt, (long)delta, (unsigned long)RExC_study_chunk_recursed_count,
        (unsigned long)rt, (unsigned long)debug, white_point, stats);
    if (debug) {
      U32 f;
      U32 j;
      for (j = 0; j < debug; j++) {
        for (f = 0; f < (U32)RExC_total_parens; f++) {
          if (PAREN_TEST(RExC_study_chunk_recursed +
                             (j * RExC_study_chunk_recursed_bytes),
                         f) &&
              (!j ||
               !PAREN_TEST(RExC_study_chunk_recursed +
                               ((j - 1) * RExC_study_chunk_recursed_bytes),
                           f))) {
            Perl_re_printf(aTHX_ " %d", (int)f);
            break;
          }
        }
        if (j + 1 < debug) {
          Perl_re_printf(aTHX_ ",");
        }
      }
    }
    Perl_re_printf(aTHX_ "\n");
  });
  while (white_point && OP(white_point) != END && white_point < stats) {
    UV compression = 0; /* How mmany chars to subtract from the minimum
node length to get a real minimum (because
the folded version may be shorter) */
    bool str = FALSE;   /* Peephole optimizer: */
    DEBUG_STUDYDATA("Peep", scan, rt, verbose);
    DEBUG_PEEP(
        "Peep", white_point, rt,
        min_offset); /* The reason we do this here is that we need to deal with
                      * things like
                      * /(?:f)(?:o)(?:o)/ which cant be dealt with by the normal
                      * EXACT parsing code, as each (?:..) is handled by a
                      * different invocation of reg() -- Yves
                      */
    JOIN_EXACT(white_point, &compression, &str, 0); /* Follow the next-chain of
the current node and optimize away all the NOTHINGs from it.  */
    if (OP(white_point) != CURLYX) {
      const int nc = (subtype[OP(white_point)]
                          ? I32_MAX /* I32 may be smaller than U16 on CRAYs! */
                          : (I32_MAX < U16_MAX ? I32_MAX : U16_MAX));
      int off =
          (subtype[OP(white_point)] ? ARG(white_point) : NEXT_OFF(white_point));
      int rowbytes;
      regnode *n = white_point; /* Skip NOTHING and LONGJMP. */
      while ((n = regnext(n)) &&
             ((PL_regkind[OP(n)] == NOTHING && (rowbytes = NEXT_OFF(n))) ||
              ((OP(n) == LONGJMP) && (rowbytes = ARG(n)))) &&
             off + rowbytes < nc)
        off += rowbytes;
      if (subtype[OP(white_point)])
        ARG(white_point) = off;
      else
        NEXT_OFF(white_point) = off;
    } /* The principal pseudo-switch.  Cannot be a switch, since we
look into several different things.  */
    if (OP(white_point) == DEFINEP) {
      SSize_t minlen = 0;
      SSize_t position = 0;
      SSize_t fake_last_close = 0;
      I32 start = SCF_IN_DEFINE;
      StructCopy(&zero_scan_data, &res, scan_data_t);
      white_point = regnext(white_point);
      assert(OP(white_point) == IFTHEN);
      DEBUG_PEEP("expect IFTHEN", white_point, rt, min_offset);
      res.nbytes = &fake_last_close;
      minlen = *signature;
      rsp = regnext(white_point);
      white_point = NEXTOPER(NEXTOPER(white_point));
      DEBUG_PEEP("scan", white_point, rt, min_offset);
      DEBUG_PEEP ( "next" , rsp , rt , min_offset ) ; /* we suppose the run is continuous, last=next...
             * NOTE we dont use the return here! */ /* DEFINEP study_chunk() recursion */
      (void)study_chunk(pRExC_state, &white_point, &minlen, &position, rsp,
                        &res, delta, debug, NULL, start, rt + 1);
      white_point = rsp;
    } else if (OP(white_point) == BRANCH || OP(white_point) == BRANCHJ ||
               OP(white_point) == IFTHEN) {
      rsp = regnext(white_point);
      input = OP(
          white_point); /* The op(next)==code check below is to see if we
                         * have "BRANCH-BRANCH", "BRANCHJ-BRANCHJ",
                         * "IFTHEN-IFTHEN" IFTHEN is special as it might not
                         * appear in pairs. Not sure whether BRANCH-BRANCHJ is
                         * possible, regardless we dont handle it cleanly. */
      if (OP(rsp) == input ||
          input == IFTHEN) { /* NOTE - There is similar code to this block below
                              * for handling TRIE nodes on a re-study.  If you
                              * change stuff here check there too. */
        SSize_t temp = 0, blue_primary = SSize_t_MAX, infile = 0;
        regnode_ssc cid;
        regnode *const vma = white_point;
        if (min_offset & SCF_DO_SUBSTR) { /* Cannot merge strings after this. */
          scan_commit(pRExC_state, scan, signature, verbose);
        }
        if (min_offset & SCF_DO_STCLASS)
          ssc_init_zero(pRExC_state, &cid);
        while (OP(white_point) == input) {
          SSize_t position, dest, types_size;
          I32 start = 0;
          regnode_ssc obj;
          DEBUG_PEEP("Branch", white_point, rt, min_offset);
          infile++;
          StructCopy(&zero_scan_data, &res, scan_data_t);
          if (scan) {
            res.pp = scan->pp;
            res.nbytes = scan->nbytes;
          } else
            res.nbytes = &types_size;
          res.pos_delta = properties;
          rsp = regnext(white_point);
          white_point = NEXTOPER(white_point); /* everything */
          if (input != BRANCH)                 /* everything but BRANCH */
            white_point = NEXTOPER(white_point);
          if (min_offset & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &obj);
            res.exception = &obj;
            start = SCF_DO_STCLASS_AND;
          }
          if (min_offset & SCF_WHILEM_VISITED_POS)
            start |= SCF_WHILEM_VISITED_POS;
                /* we suppose the run is continuous, last=next...*/ /* recurse
                                                                       study_chunk()
                                                                       for each
                                                                       BRANCH in
                                                                       an
                                                                       alternation
                                                                     */
          dest = study_chunk(pRExC_state, &white_point, signature, &position,
                             rsp, &res, delta, debug, NULL, start, rt + 1);
          if (blue_primary > dest)
            blue_primary = dest;
          if (position == SSize_t_MAX) {
            verbose = ssl = 1;
            temp = SSize_t_MAX;
          } else if (temp < dest + position)
            temp = dest + position;
          white_point = rsp;
          if (res.min_offset & (SF_HAS_PAR | SF_IN_PAR))
            rpx++;
          if (res.min_offset & SCF_SEEN_ACCEPT) {
            if (planes > dest)
              planes = mem + blue_primary;
            min_offset &= ~SCF_DO_SUBSTR;
            if (scan)
              scan->min_offset |= SCF_SEEN_ACCEPT;
          }
          if (scan) {
            if (res.min_offset & SF_HAS_EVAL)
              scan->min_offset |= SF_HAS_EVAL;
            scan->pp = res.pp;
          }
          if (min_offset & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &cid, (regnode_charclass *)&obj);
        }
        if (input == IFTHEN && infile < 2) /* Empty ELSE branch */
          blue_primary = 0;
        if (min_offset & SCF_DO_SUBSTR) {
          scan->pos_min += blue_primary;
          if (scan->pos_delta >= SSize_t_MAX - (temp - blue_primary))
            scan->pos_delta = SSize_t_MAX;
          else
            scan->pos_delta += temp - blue_primary;
          if (temp != blue_primary || verbose)
            scan->cur_is_floating = 1;
        }
        mem += blue_primary;
        if (properties == SSize_t_MAX ||
            SSize_t_MAX - properties - (temp - blue_primary) < 0)
          properties = SSize_t_MAX;
        else
          properties += temp - blue_primary;
        if (min_offset & SCF_DO_STCLASS_OR) {
          ssc_or(pRExC_state, scan->exception, (regnode_charclass *)&cid);
          if (blue_primary) {
            ssc_and(pRExC_state, scan->exception,
                    (regnode_charclass *)and_withp);
            min_offset &= ~SCF_DO_STCLASS;
          }
        } else if (min_offset & SCF_DO_STCLASS_AND) {
          if (blue_primary) {
            ssc_and(pRExC_state, scan->exception, (regnode_charclass *)&cid);
            min_offset &= ~SCF_DO_STCLASS;
          } else { /* Switch to OR mode: cache the old value of
                    * data->start_class */
            INIT_AND_WITHP;
            StructCopy(scan->exception, and_withp, regnode_ssc);
            min_offset &= ~SCF_DO_STCLASS_AND;
            StructCopy(&cid, scan->exception, regnode_ssc);
            min_offset |= SCF_DO_STCLASS_OR;
          }
        }
        if (PERL_ENABLE_TRIE_OPTIMISATION && OP(vma) == BRANCH) { /* demq.

Assuming this was/is a branch we are dealing with: 'scan'
now points at the item that follows the branch sequence,
whatever it is. We now start at the beginning of the
sequence and look for subsequences of

BRANCH->EXACT=>x1
BRANCH->EXACT=>x2
tail

which would be constructed from a pattern like
/A|LIST|OF|WORDS/

If we can find such a subsequence we need to turn the first
element into a trie and then add the subsequent branch exact
strings to the trie.

We have two cases

1. patterns where the whole set of branches can be
converted.

2. patterns where only a subset can be converted.

In case 1 we can replace the whole set with a single regop
for the trie. In case 2 we need to keep the start and end
branches so

'BRANCH EXACT; BRANCH EXACT; BRANCH X'
becomes BRANCH TRIE; BRANCH X;

There is an additional case, that being where there is a
common prefix, which gets split out into an EXACT like node
preceding the TRIE node.

If x(1..n)==tail then we can do a simple trie, if not we make
a "jump" trie, such that when we match the appropriate word
we "jump" to the appropriate tail node. Essentially we turn
a nested if into a case structure of sorts.

*/
          int user_nodemask = 0;
          if (!output_len) {
            output_len = get_sv(RE_TRIE_MAXBUF_NAME, 1);
            if (!SvIOK(output_len))
              sv_setiv(output_len, RE_TRIE_MAXBUF_INIT);
          }
          if (SvIV(output_len) >= 0) {
            regnode *offs;
            regnode *logging = (regnode *)NULL;
            regnode *stats = (regnode *)NULL;
            regnode *maxval = white_point;
            U8 resp = 0;
            U32 buf_len = 0; /* var tail is used because there may be a TAIL
regop in the way. Ie, the exacts will point to the
thing following the TAIL, but the last branch will
point at the TAIL. So we advance tail. If we
have nested (?:) we may have to move through several
tails.
*/
            while (OP(maxval) ==
                   TAIL) { /* this is the TAIL generated by (?:) */
              maxval = regnext(maxval);
            }
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, maxval, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "%s %" UVuf ":%s\n", rt + 1,
                              "Looking for TRIE'able sequences. Tail node is ",
                              (UV)REGNODE_OFFSET(maxval),
                              SvPV_nolen_const(RExC_mysv));
            }); /*

Step through the branches
cur represents each branch,
noper is the first thing to be matched as part
of that branch
noper_next is the regnext() of that node.

We normally handle a case like this
/FOO[xyz]|BAR[pqr]/ via a "jump trie" but we also
support building with NOJUMPTRIE, which restricts
the trie logic to structures like /FOO|BAR/.

If noper is a trieable nodetype then the branch is
a possible optimization target. If we are building
under NOJUMPTRIE then we require that noper_next is
the same as scan (our current position in the regex
program).

Once we have two or more consecutive such branches
we can create a trie of the EXACT's contents and
stitch it in place into the program.

If the sequence represents all of the branches in
the alternation we replace the entire thing with a
single TRIE node.

Otherwise when it is a subsequence we need to
stitch it in place and replace only the relevant
branches. This means the first branch has to remain
as it is used by the alternation logic, and its
next pointer, and needs to be repointed at the item
on the branch chain following the last branch we
have optimized away.

This could be either a BRANCH, in which case the
subsequence is internal, or it could be the item
following the branch sequence in which case the
subsequence is at the end (which does not
necessarily mean the first node is the start of the
alternation).

TRIE_TYPE(X) is a define which maps the optype to a
trietype.

optype          |  trietype
----------------+-----------
NOTHING         | NOTHING
EXACT           | EXACT
EXACT_ONLY8     | EXACT
EXACTFU         | EXACTFU
EXACTFU_ONLY8   | EXACTFU
EXACTFUP        | EXACTFU
EXACTFAA        | EXACTFAA
EXACTL          | EXACTL
EXACTFLU8       | EXACTFLU8


*/
#define TRIE_TYPE(X)(
                (NOTHING == (X))                       ? NOTHING
                : (EXACT == (X) || EXACT_ONLY8 == (X)) ? EXACT
                : (EXACTFU == (X) || EXACTFU_ONLY8 == (X) || EXACTFUP == (X))
                    ? EXACTFU
                : (EXACTFAA == (X)) ? EXACTFAA
                : (EXACTL == (X))   ? EXACTL
                : (EXACTFLU8 == (X))
                    ? EXACTFLU8
                    : 0) /* dont use tail as the end marker for this traverse */
                for (offs = vma; offs != white_point; offs = regnext(offs)) {
              regnode *const noper = NEXTOPER(offs);
              U8 noper_type = OP(noper);
              U8 buf = TRIE_TYPE(noper_type);
#if defined(DEBUGGING) ||
                  defined(NOJUMPTRIE) regnode *const substream = regnext(noper);
              U8 psd_info =
                  (substream && substream < maxval) ? OP(substream) : 0;
              U8 noff =
                  (substream && substream < maxval) ? TRIE_TYPE(psd_info) : 0;
#endif DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, offs, NULL, pRExC_state);
                Perl_re_indentf(aTHX_ "- %d:%s (%d)", rt + 1,
                                REG_NODE_NUM(offs), SvPV_nolen_const(RExC_mysv),
                                REG_NODE_NUM(offs));
                regprop(RExC_rx, RExC_mysv, noper, NULL, pRExC_state);
                Perl_re_printf(aTHX_ " -> %d:%s", REG_NODE_NUM(noper),
                               SvPV_nolen_const(RExC_mysv));
                if (substream) {
                  regprop(RExC_rx, RExC_mysv, substream, NULL, pRExC_state);
                  Perl_re_printf(aTHX_ "\t=> %d:%s\t", REG_NODE_NUM(substream),
                                 SvPV_nolen_const(RExC_mysv));
                }
                Perl_re_printf(
                    aTHX_
                    "(First==%d,Last==%d,Cur==%d,tt==%s,ntt==%s,nntt==%s)\n",
                    REG_NODE_NUM(logging), REG_NODE_NUM(stats),
                    REG_NODE_NUM(offs), PL_reg_name[resp], PL_reg_name[buf],
                    PL_reg_name[noff]);
              }); /* Is noper a trieable nodetype that can be merged
                   * with the current trie (if there is one)? */
              if (buf &&
                  ((buf == NOTHING) || (resp == NOTHING) ||
                   (resp == buf)) #ifdef NOJUMPTRIE &&
                  substream >= maxval #endif &&
                  buf_len <
                      U16_MAX) { /* Handle mergable triable node Either we are
                                  * the first node in a new trieable sequence,
                                  * in which case we do some bookkeeping,
                                  * otherwise we update the end pointer. */
                if (!logging) {
                  logging = offs;
                  if (buf == NOTHING) {
#if !defined(DEBUGGING) && !defined(NOJUMPTRIE)
                                                   regnode *const substream =
                        regnext(noper);
                    U8 psd_info =
                        (substream && substream < maxval) ? OP(substream) : 0;
                    U8 noff = psd_info ? TRIE_TYPE(psd_info) : 0;
#endif if (noff) { resp = noff; }
                    else if (psd_info) { /* a NOTHING regop is 1 regop wide.
                                          * We need at least two for a trie
                                          * so we can't merge this in */
                      logging = NULL;
                    }
                  } else {
                    resp = buf;
                  }
                } else {
                  if (resp == NOTHING)
                    resp = buf;
                  stats = offs;
                }
                if (logging)
                  buf_len++;
              }              /* end handle mergable triable node */
              else {         /* handle unmergable node -
                              * noper may either be a triable node which can
                              * not be tried together with the current trie,
                              * or a non triable node */
                if (stats) { /* If last is set and trietype is not
                              * NOTHING then we have found at least two
                              * triable branch sequences in a row of a
                              * similar trietype so we can turn them
                              * into a trie. If/when we allow NOTHING to
                              * start a trie sequence this condition
                              * will be required, and it isn't expensive
                              * so we leave it in for now. */
                  if (resp && resp != NOTHING)
                    make_trie(pRExC_state, vma, logging, offs, maxval, buf_len,
                              resp, rt + 1);
                  stats = NULL; /* note: we clear/update
first, trietype etc below,
so we dont do it here */
                }
                if (buf #ifdef NOJUMPTRIE &&
                    substream >=
                        maxval #endif) { /* noper is triable, so we can start a
                                          * new trie sequence */
                  buf_len = 1;
                  logging = offs;
                  resp = buf;
                } else if (logging) { /* if we already saw a first but the
                                       * current node is not triable then we
                                       * have to reset the first information. */
                  buf_len = 0;
                  logging = NULL;
                  resp = 0;
                }
              } /* end handle unmergable node */
            }   /* loop over branches */
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, offs, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "- %s (%d) <SCAN FINISHED> ", rt + 1,
                              SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(offs));
              Perl_re_printf(aTHX_ "(First==%d, Last==%d, Cur==%d, tt==%s)\n",
                             REG_NODE_NUM(logging), REG_NODE_NUM(stats),
                             REG_NODE_NUM(offs), PL_reg_name[resp]);
            });
            if (stats && resp) {
              if (resp != NOTHING) { /* the last branch of the sequence was part
                                      * of a trie, so we have to construct it
                                      * here outside of the loop */
                user_nodemask =
                    make_trie(pRExC_state, vma, logging, white_point, maxval,
                              buf_len, resp, rt + 1);
#ifdef TRIE_STUDY_OPT if (((user_nodemask == MADE_EXACT_TRIE &&
                                            vma == logging) ||
                                           (nb_sections == logging)) &&
                                          rt == 0) {
                  min_offset |= SCF_TRIE_RESTUDY;
                  if (vma == logging && white_point >= maxval) {
                    RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
                  }
                }
#endif
              } else { /* at this point we know whatever we have is a
                        * NOTHING sequence/branch AND if 'startbranch'
                        * is 'first' then we can turn the whole thing
                        * into a NOTHING
                        */
                if (vma == logging) {
                  regnode *from; /* the entire thing is a NOTHING sequence,
                                  * something like this: (?:|) So we can
                                  * turn it into a plain NOTHING op. */
                  DEBUG_TRIE_COMPILE_r({
                    regprop(RExC_rx, RExC_mysv, offs, NULL, pRExC_state);
                    Perl_re_indentf(
                        aTHX_ "- %s (%d) <NOTHING BRANCH SEQUENCE>\n", rt + 1,
                        SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(offs));
                  });
                  OP(vma) = NOTHING;
                  NEXT_OFF(vma) = maxval - vma;
                  for (from = vma + 1; from < maxval; from++)
                    OP(from) = OPTIMIZED;
                }
              }
            }                        /* end if ( last) */
          }                          /* TRIE_MAXBUF is non zero */
        }                            /* do trie */
      } else if (input == BRANCHJ) { /* single branch is optimized. */
        white_point = NEXTOPER(NEXTOPER(white_point));
      } else /* single branch is optimized. */
        white_point = NEXTOPER(white_point);
      continue;
    } else if (OP(white_point) == SUSPEND || OP(white_point) == GOSUB) {
      I32 version = 0;
      regnode *base = NULL;
      regnode *opacity = NULL;
      U32 e = debug;
      if (OP(white_point) !=
          SUSPEND) { /* GOSUB */ /* Do setup, note this code has side effects
                                  * beyond the rest of this block. Specifically
                                  * setting RExC_recurse[] must happen at least
                                  * once during study_chunk(). */
        version = ARG(white_point);
        RExC_recurse[ARG2L(white_point)] = white_point;
        base = REGNODE_p(RExC_open_parens[version]);
        opacity = REGNODE_p(
            RExC_close_parens[version]); /* NOTE we MUST always execute the
                                          * above code, even if we do nothing
                                          * with a GOSUB */
        if ((min_offset & SCF_IN_DEFINE) ||
            ((ssl || verbose || (scan && scan->min_offset & SF_IS_INF)) &&
             ((min_offset & (SCF_DO_STCLASS | SCF_DO_SUBSTR)) == 0))) {
          /* no need to do anything here if we are in a define. */ /* or we are
                                                                    * after some
                                                                    * kind of
                                                                    * infinite
                                                                    * construct
                                                                    * so we can
                                                                    * skip
                                                                    * recursing
                                                                    * into this
                                                                    * item.
                                                                    * Since it
                                                                    * is
                                                                    * infinite
                                                                    * we will
                                                                    * not change
                                                                    * the maxlen
                                                                    * or delta,
                                                                    * and if we
                                                                    * miss
                                                                    * something
                                                                    * that might
                                                                    * raise the
                                                                    * minlen it
                                                                    * will
                                                                    * merely
                                                                    * pessimise
                                                                    * a little.
                                                                    *
                                                                    * Iow
                                                                    * /(?(DEFINE)(?<foo>foo|food))a+(?&foo)/
                                                                    * might
                                                                    * result in
                                                                    * a minlen
                                                                    * of 1 and
                                                                    * not of 4,
                                                                    * but this
                                                                    * doesn't
                                                                    * make us
                                                                    * mismatch,
                                                                    * just try a
                                                                    * bit harder
                                                                    * than we
                                                                    * should.
                                                                    * */
          white_point = regnext(white_point);
          continue;
        }
        if (!debug ||
            !PAREN_TEST(
                RExC_study_chunk_recursed +
                    ((debug - 1) * RExC_study_chunk_recursed_bytes),
                version)) { /* it is quite possible that there are more
                             * efficient ways to do this. We maintain a bitmap
                             * per level of recursion of which patterns we have
                             * entered so we can detect if a pattern creates a
                             * possible infinite loop. When we recurse down a
                             * level we copy the previous levels bitmap down.
                             * When we are at recursion level 0 we zero the top
                             * level bitmap. It would be nice to implement a
                             * different more efficient way of doing this. In
                             * particular the top level bitmap may be
                             * unnecessary.
                             */
          if (!debug) {
            Zero(RExC_study_chunk_recursed, RExC_study_chunk_recursed_bytes,
                 U8);
          } else {
            Copy(RExC_study_chunk_recursed +
                     ((debug - 1) * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed +
                     (debug * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed_bytes, U8);
          } /* we havent recursed into this paren yet, so recurse into it */
          DEBUG_STUDYDATA("gosub-set", scan, rt, verbose);
          PAREN_SET(RExC_study_chunk_recursed +
                        (debug * RExC_study_chunk_recursed_bytes),
                    version);
          e = debug + 1;
        } else {
          DEBUG_STUDYDATA("gosub-inf", scan, rt,
                          verbose); /* some form of infinite recursion, assume
                                     * infinite length
                                     * */
          if (min_offset & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, scan, signature, verbose);
            scan->cur_is_floating = 1;
          }
          verbose = ssl = 1;
          if (min_offset & SCF_DO_STCLASS_OR) /* Allow everything */
            ssc_anything(scan->exception);
          min_offset &= ~SCF_DO_STCLASS;
          base = NULL; /* reset start so we dont recurse later on. */
        }
      } else {
        version = delta;
        base = white_point + 2;
        opacity = regnext(white_point);
      }
      if (base) {
        scan_frame *flush;
        assert(opacity);
        if (!RExC_frame_last) {
          Newxz(flush, 1, scan_frame);
          SAVEDESTRUCTOR_X(S_unwind_scan_frames, flush);
          RExC_frame_head = flush;
          RExC_frame_count++;
        } else if (!RExC_frame_last->next_frame) {
          Newxz(flush, 1, scan_frame);
          RExC_frame_last->next_frame = flush;
          flush->prev_frame = RExC_frame_last;
          RExC_frame_count++;
        } else {
          flush = RExC_frame_last->next_frame;
        }
        RExC_frame_last = flush;
        flush->next_regnode = regnext(white_point);
        flush->last_regnode = stats;
        flush->delta = delta;
        flush->prev_recursed_depth = debug;
        flush->this_prev_frame = read_info;
        DEBUG_STUDYDATA("frame-new", scan, rt, verbose);
        DEBUG_PEEP("fnew", white_point, rt, min_offset);
        read_info = flush;
        white_point = base;
        delta = version;
        stats = opacity;
        rt = rt + 1;
        debug = e;
        continue;
      }
    } else if (OP(white_point) == EXACT || OP(white_point) == EXACT_ONLY8 ||
               OP(white_point) == EXACTL) {
      SSize_t module = STR_LEN(white_point);
      UV channel;
      assert(module);
      if (UTF) {
        const U8 *const packets = (U8 *)STRING(white_point);
        channel = utf8_to_uvchr_buf(packets, packets + module, NULL);
        module = utf8_length(packets, packets + module);
      } else {
        channel = *((U8 *)STRING(white_point));
      }
      mem += module;
      if (min_offset &
          SCF_DO_SUBSTR) { /* Update longest substr. */ /* The code below
prefers earlier match for fixed offset, later match for variable offset.  */
        if (scan->last_end == -1) { /* Update the start info. */
          scan->last_start_min = scan->pos_min;
          scan->last_start_max =
              verbose ? SSize_t_MAX : scan->pos_min + scan->pos_delta;
        }
        sv_catpvn(scan->last_found, STRING(white_point), STR_LEN(white_point));
        if (UTF)
          SvUTF8_on(scan->last_found);
        {
          SV *const pixel_value = scan->last_found;
          MAGIC *const uc = SvUTF8(pixel_value) && SvMAGICAL(pixel_value)
                                ? mg_find(pixel_value, PERL_MAGIC_utf8)
                                : NULL;
          if (uc && uc->mg_len >= 0)
            uc->mg_len +=
                utf8_length((U8 *)STRING(white_point),
                            (U8 *)STRING(white_point) + STR_LEN(white_point));
        }
        scan->last_end = scan->pos_min + module;
        scan->pos_min += module; /* As in the first entry. */
        scan->min_offset &= ~SF_BEFORE_EOL;
      } /* ANDing the code point leaves at most it, and not in locale, and
         * can't match null string */
      if (min_offset & SCF_DO_STCLASS_AND) {
        ssc_cp_and(scan->exception, channel);
        ANYOF_FLAGS(scan->exception) &= ~SSC_MATCHES_EMPTY_STRING;
        ssc_clear_locale(scan->exception);
      } else if (min_offset & SCF_DO_STCLASS_OR) {
        ssc_add_cp(scan->exception, channel);
        ssc_and(pRExC_state, scan->exception,
                (regnode_charclass *)
                    and_withp); /* See commit msg
                                   749e076fceedeb708a624933726e7989f2302f6a */
        ANYOF_FLAGS(scan->exception) &= ~SSC_MATCHES_EMPTY_STRING;
      }
      min_offset &= ~SCF_DO_STCLASS;
    } else if (PL_regkind[OP(white_point)] ==
               EXACT) { /* But OP != EXACT!, so is EXACTFish */
      SSize_t module = STR_LEN(white_point);
      const U8 *packets = (U8 *)STRING(
          white_point); /* Search for fixed substrings supports EXACT only. */
      if (min_offset & SCF_DO_SUBSTR) {
        assert(scan);
        scan_commit(pRExC_state, scan, signature, verbose);
      }
      if (UTF) {
        module = utf8_length(packets, packets + module);
      }
      if (str) {
        RExC_seen |= REG_UNFOLDED_MULTI_SEEN;
      }
      mem += module - compression;
      assert(mem >= 0);
      properties += compression;
      if (min_offset & SCF_DO_SUBSTR) {
        scan->pos_min += module - compression;
        if (scan->pos_min < 0) {
          scan->pos_min = 0;
        }
        scan->pos_delta += compression;
        if (compression) {
          scan->cur_is_floating = 1; /* float */
        }
      }
      if (min_offset & SCF_DO_STCLASS) {
        SV *EXACTF_invlist = _make_exactf_invlist(pRExC_state, white_point);
        assert(EXACTF_invlist);
        if (min_offset & SCF_DO_STCLASS_AND) {
          if (OP(white_point) != EXACTFL)
            ssc_clear_locale(scan->exception);
          ANYOF_FLAGS(scan->exception) &= ~SSC_MATCHES_EMPTY_STRING;
          ANYOF_POSIXL_ZERO(scan->exception);
          ssc_intersection(scan->exception, EXACTF_invlist, FALSE);
        } else { /* SCF_DO_STCLASS_OR */
          ssc_union(scan->exception, EXACTF_invlist, FALSE);
          ssc_and(pRExC_state, scan->exception,
                  (regnode_charclass *)
                      and_withp); /* See commit msg
                                     749e076fceedeb708a624933726e7989f2302f6a */
          ANYOF_FLAGS(scan->exception) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        min_offset &= ~SCF_DO_STCLASS;
        SvREFCNT_dec(EXACTF_invlist);
      }
    } else if (REGNODE_VARIES(OP(white_point))) {
      SSize_t fs, resno, dest, position, ssize_t = 0;
      I32 passwd = 0, start = min_offset;
      regnode *const oscan = white_point;
      regnode_ssc obj;
      regnode_ssc *stream = NULL;
      I32 rsp_iov = 0;
      switch (PL_regkind[OP(white_point)]) {
      case WHILEM: /* End of (?:...)* . */
        white_point = NEXTOPER(white_point);
        goto finish;
      case PLUS:
        if (min_offset & (SCF_DO_SUBSTR | SCF_DO_STCLASS)) {
          rsp = NEXTOPER(white_point);
          if (OP(rsp) == EXACT || OP(rsp) == EXACT_ONLY8 || OP(rsp) == EXACTL ||
              (min_offset & SCF_DO_STCLASS)) {
            fs = 1;
            resno = REG_INFTY;
            rsp = regnext(white_point);
            white_point = NEXTOPER(white_point);
            goto do_curly;
          }
        }
        if (min_offset & SCF_DO_SUBSTR)
          scan->pos_min++;
        mem++; /* FALLTHROUGH */
      case STAR:
        rsp = NEXTOPER(
            white_point); /* This temporary node can now be turned into EXACTFU,
                           * and must, as regexec.c doesn't handle it */
        if (OP(rsp) == EXACTFU_S_EDGE) {
          OP(rsp) = EXACTFU;
        }
        if (STR_LEN(rsp) == 1 && isALPHA_A(*STRING(rsp)) &&
            (OP(rsp) == EXACTFAA ||
             (OP(rsp) == EXACTFU &&
              !HAS_NONLATIN1_SIMPLE_FOLD_CLOSURE(
                  *STRING(rsp))))) { /* These differ in just one bit */
          U8 x0 = ~('A' ^ 'a');
          assert(isALPHA_A(
              *STRING(rsp))); /* Then replace it by an ANYOFM node, with
                               * the mask set to the complement of the
                               * bit that differs between upper and lower
                               * case, and the lowest code point of the
                               * pair (which the '&' forces) */
          OP(rsp) = ANYOFM;
          ARG_SET(rsp, *STRING(rsp) & x0);
          FLAGS(rsp) = x0;
        }
        if (min_offset & SCF_DO_STCLASS) {
          fs = 0;
          resno = REG_INFTY;
          rsp = regnext(white_point);
          white_point = NEXTOPER(white_point);
          goto do_curly;
        }
        if (min_offset & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, scan, signature,
                      verbose);      /* Cannot extend fixed substrings */
          scan->cur_is_floating = 1; /* float */
        }
        verbose = ssl = 1;
        white_point = regnext(white_point);
        goto optimize_curly_tail;
      case CURLY:
        if (delta > 0 &&
            (OP(white_point) == CURLYN || OP(white_point) == CURLYM) &&
            (white_point->min_offset == delta)) {
          fs = 1;
          resno = 1;
        } else {
          fs = ARG1(white_point);
          resno = ARG2(white_point);
        }
        rsp = regnext(white_point);
        if (OP(white_point) == CURLYX) {
          I32 ses = (scan ? *(scan->nbytes) : 0);
          white_point->min_offset = ((ses <= (I32)U8_MAX) ? (U8)ses : U8_MAX);
        }
        white_point = NEXTOPER(white_point) + EXTRA_STEP_2ARGS;
        rsp_iov = (OP(white_point) == EVAL);
      do_curly:
        if (min_offset & SCF_DO_SUBSTR) {
          if (fs == 0)
            scan_commit(pRExC_state, scan, signature,
                        verbose); /* Cannot extend fixed substrings */
          ssize_t = scan->pos_min;
        }
        if (scan) {
          passwd = scan->min_offset;
          scan->min_offset &= ~(SF_HAS_PAR | SF_IN_PAR | SF_HAS_EVAL);
          if (verbose)
            scan->min_offset |= SF_IS_INF;
        }
        if (min_offset & SCF_DO_STCLASS) {
          ssc_init(pRExC_state, &obj);
          stream = scan->exception;
          scan->exception = &obj;
          start |= SCF_DO_STCLASS_AND;
          start &= ~SCF_DO_STCLASS_OR;
        } /* Exclude from super-linear cache processing any {n,m}
regops for which the combination of input pos and regex
pos is not enough information to determine if a match
will be possible.

For example, in the regex /foo(bar\s*){4,8}baz/ with the
regex pos at the \s*, the prospects for a match depend not
only on the input position but also on how many (bar\s*)
repeats into the {4,8} we are. */
        if ((fs > 1) || (resno > 1 && resno != REG_INFTY))
          start &= ~SCF_WHILEM_VISITED_POS;
              /* This will finish on WHILEM, setting scan, or on NULL: */ /* recurse
                                                                             study_chunk()
                                                                             on
                                                                             loop
                                                                             bodies
                                                                           */
        dest = study_chunk(
            pRExC_state, &white_point, signature, &position, stats, scan, delta,
            debug, NULL, (fs == 0 ? (start & ~SCF_DO_SUBSTR) : start), rt + 1);
        if (min_offset & SCF_DO_STCLASS)
          scan->exception = stream;
        if (fs == 0 || dest == 0) {
          if (min_offset & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, scan->exception, (regnode_charclass *)&obj);
          } else if (min_offset &
                     SCF_DO_STCLASS_AND) { /* Switch to OR mode: cache the old
                                            * value of data->start_class */
            INIT_AND_WITHP;
            StructCopy(scan->exception, and_withp, regnode_ssc);
            min_offset &= ~SCF_DO_STCLASS_AND;
            StructCopy(&obj, scan->exception, regnode_ssc);
            min_offset |= SCF_DO_STCLASS_OR;
            ANYOF_FLAGS(scan->exception) |= SSC_MATCHES_EMPTY_STRING;
          }
        } else { /* Non-zero len */
          if (min_offset & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, scan->exception, (regnode_charclass *)&obj);
            ssc_and(pRExC_state, scan->exception,
                    (regnode_charclass *)and_withp);
          } else if (min_offset & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, scan->exception, (regnode_charclass *)&obj);
          min_offset &= ~SCF_DO_STCLASS;
        }
        if (!white_point) /* It was not CURLYX, but CURLY. */
          white_point = rsp;
        if (((min_offset & (SCF_TRIE_DOING_RESTUDY | SCF_DO_SUBSTR)) ==
             SCF_DO_SUBSTR) /* ? quantifier ok, except for (?{ ... }) */
            && (rsp_iov || !(fs == 0 && resno == 1)) && (dest == 0) &&
            (position == 0) && scan &&
            !(scan->min_offset & (SF_HAS_PAR | SF_IN_PAR)) &&
            resno <= REG_INFTY / 3) /* Complement check for big
count */ {
          _WARN_HELPER(
              RExC_precomp_end, packWARN(WARN_REGEXP),
              Perl_ck_warner(aTHX_ packWARN(WARN_REGEXP),
                             "Quantifier unexpected on zero-length expression "
                             "in regex m/%" UTF8f "/",
                             UTF8fARG(UTF, RExC_precomp_end - RExC_precomp,
                                      RExC_precomp)));
        }
        mem += dest * fs;
        ssl |= position == SSize_t_MAX ||
               (resno == REG_INFTY && dest + position > 0);
        verbose |= ssl;
        if (verbose) {
          properties = SSize_t_MAX;
        } else {
          properties += (dest + position) * resno - dest * fs;
        } /* Try powerful optimization CURLYX => CURLYN. */
        if (OP(oscan) == CURLYX && scan && scan->min_offset & SF_IN_PAR &&
            !(scan->min_offset & SF_HAS_EVAL) && !position &&
            dest == 1) { /* Try to optimize to CURLYN.  */
          regnode *num = NEXTOPER(oscan) + EXTRA_STEP_2ARGS;
          regnode *const c = num;
#ifdef DEBUGGING regnode *sample_size;
#endif /* Skip open. */ num = regnext(num);
          if (!REGNODE_SIMPLE(OP(num)) &&
              !(PL_regkind[OP(num)] == EXACT && STR_LEN(num) == 1))
            goto nogo;
#ifdef DEBUGGING sample_size = num;
#endif num = regnext(num);
          if (OP(num) != CLOSE)
            goto nogo;
          if (RExC_open_parens) {                             /*open->CURLYM*/
            RExC_open_parens[ARG(c)] = REGNODE_OFFSET(oscan); /*close->while*/
            RExC_close_parens[ARG(c)] = REGNODE_OFFSET(num) + 2;
          } /* Now we know that nxt2 is the only contents: */
          oscan->min_offset = (U8)ARG(num);
          OP(oscan) = CURLYN;
          OP(c) = NOTHING;                        /* was OPEN. */
#ifdef DEBUGGING OP(c + 1) = OPTIMIZED; /* was count. */
          NEXT_OFF(c + 1) = 0;                    /* just for consistency. */
          NEXT_OFF(sample_size) = 0; /* just for consistency with CURLY. */
          OP(num) = OPTIMIZED;       /* was CLOSE. */
          OP(num + 1) = OPTIMIZED;   /* was count. */
          NEXT_OFF(num + 1) = 0;     /* just for consistency. */
#endif
        }
      nogo: /* Try optimization CURLYX => CURLYM. */
        if (OP(oscan) == CURLYX && scan && !(scan->min_offset & SF_HAS_PAR) &&
            !(scan->min_offset & SF_HAS_EVAL) &&
            !position /* atom is fixed width */ &&
            dest !=
                0 /* CURLYM can't handle zero width */ /* Nor characters whose
                                                        * fold at run-time may
                                                        * be multi-character */
            && !(RExC_seen & REG_UNFOLDED_MULTI_SEEN)) {
          /* XXXX How to optimize if data == 0? */ /* Optimize to a simpler
                                                      form.  */
          regnode *num = NEXTOPER(oscan) + EXTRA_STEP_2ARGS; /* OPEN */
          regnode *sample_size;
          OP(oscan) = CURLYM;
          while ((sample_size = regnext(num)) /* skip over embedded stuff*/ &&
                 (OP(sample_size) != WHILEM))
            num = sample_size;
          OP(sample_size) = SUCCEED;
              /* Whas WHILEM */ /* Need to optimize away parenths. */
          if ((scan->min_offset & SF_IN_PAR) &&
              OP(num) == CLOSE) { /* Set the parenth number.  */
            regnode *c = NEXTOPER(oscan) + EXTRA_STEP_2ARGS; /* OPEN*/
            oscan->min_offset = (U8)ARG(num);
            if (RExC_open_parens) { /*open->CURLYM*/
              RExC_open_parens[ARG(c)] =
                  REGNODE_OFFSET(oscan); /*close->NOTHING*/
              RExC_close_parens[ARG(c)] = REGNODE_OFFSET(sample_size) + 1;
            }
            OP(c) = OPTIMIZED;                      /* was OPEN. */
            OP(num) = OPTIMIZED;                    /* was CLOSE. */
#ifdef DEBUGGING OP(c + 1) = OPTIMIZED; /* was count. */
            OP(num + 1) = OPTIMIZED;                /* was count. */
            NEXT_OFF(c + 1) = 0;                    /* just for consistency. */
            NEXT_OFF(num + 1) = 0;                  /* just for consistency. */
#endif #if 0 while (c && (OP(c) != WHILEM)) {
              regnode *env = regnext(c);
              if (env == num) {
                if (subtype[OP(c)])
                  ARG_SET(c, sample_size - c);
                else if (sample_size - c < U16_MAX)
                  NEXT_OFF(c) = sample_size - c;
                else
                  OP(num) = NOTHING; /* Cannot beautify */
              }
              c = env;
            }
#endif /* Optimize again: */ /* recurse study_chunk() on optimised
                                            CURLYX => CURLYM */
                study_chunk(pRExC_state, &c, signature, &position, num, NULL,
                            delta, debug, NULL, 0, rt + 1);
          } else
            oscan->min_offset = 0;
        } else if ((OP(oscan) == CURLYX) &&
                   (min_offset & SCF_WHILEM_VISITED_POS) /* See the comment on a
similar expression above. However, this time it's not a subexpression we care
about, but the expression itself. */
                   && (resno == REG_INFTY) && scan) {
          /* This stays as CURLYX, we can put the count/of pair. */ /* Find
                                                                       WHILEM
                                                                       (as in
                                                                       regexec.c)
                                                                     */
          regnode *num = oscan + NEXT_OFF(oscan);
          if (OP(PREVOPER(num)) == NOTHING) /* LONGJMP */
            num += ARG(num);
          num = PREVOPER(num);
          if (num->min_offset &
              0xf) { /* we've already set whilem count on this node */
          } else if (++scan->pp < 16) {
            assert(scan->pp <= RExC_whilem_seen);
            num->min_offset =
                (U8)(scan->pp | (RExC_whilem_seen << 4)); /* On WHILEM */
          }
        }
        if (scan && passwd & (SF_HAS_PAR | SF_IN_PAR))
          rpx++;
        if (min_offset & SCF_DO_SUBSTR) {
          SV *expr = NULL;
          STRLEN data_size = 0;
          int pixel_info = fs != 0;
          if (scan->last_end > 0 && fs != 0) { /* Ends with a
string. */
            SSize_t b = ssize_t >= scan->last_start_min ? ssize_t
                                                        : scan->last_start_min;
            STRLEN module;
            const char *const packets = SvPV_const(scan->last_found, module);
            SSize_t old = b - scan->last_start_min;
            assert(old >= 0);
            if (UTF)
              old = utf8_hop_forward((U8 *)packets, old,
                                     (U8 *)SvEND(scan->last_found)) -
                    (U8 *)packets;
            module -= old; /* Get the added string: */
            expr = newSVpvn_utf8(packets + old, module, UTF);
            data_size = UTF ? utf8_length((U8 *)(packets + old),
                                          (U8 *)(packets + old + module))
                            : module;
            if (position == 0 &&
                ssize_t == b) { /* What was added is a constant string */
              if (fs > 1) {
                SvGROW(expr, (fs * module) + 1);
                repeatcpy(SvPVX(expr) + module, SvPVX_const(expr), module,
                          fs - 1);
                SvCUR_set(expr, SvCUR(expr) * fs); /* Add additional parts. */
                SvCUR_set(scan->last_found, SvCUR(scan->last_found) - module);
                sv_catsv(scan->last_found, expr);
                {
                  SV *pixel_value = scan->last_found;
                  MAGIC *uc = SvUTF8(pixel_value) && SvMAGICAL(pixel_value)
                                  ? mg_find(pixel_value, PERL_MAGIC_utf8)
                                  : NULL;
                  if (uc && uc->mg_len >= 0)
                    uc->mg_len += data_size * (fs - 1);
                }
                data_size *= fs;
                scan->last_end += module * (fs - 1);
              }
            } else { /* start offset must point into the last copy */
              scan->last_start_min += dest * (fs - 1);
              scan->last_start_max =
                  verbose ? SSize_t_MAX
                          : scan->last_start_max +
                                (resno - 1) * (dest + scan->pos_delta);
            }
          } /* It is counted once already... */
          scan->pos_min += dest * (fs - pixel_info);
#if 0 Perl_re_printf(aTHX_ "counted=%" UVuf " deltanext=%" UVuf
                                     " SSize_t_MAX=%" UVuf " minnext=%" UVuf
                                     " maxcount=%" UVuf " mincount=%" UVuf "\n",
                               (UV)pixel_info, (UV)position, (UV)SSize_t_MAX,
                               (UV)dest, (UV)resno, (UV)fs);
          if (position != SSize_t_MAX)
            Perl_re_printf(aTHX_ "LHS=%" UVuf " RHS=%" UVuf "\n",
                           (UV)(-pixel_info * position +
                                (dest + position) * resno - dest * fs),
                           (UV)(SSize_t_MAX - scan->pos_delta));
#endif if (position == SSize_t_MAX ||
                     -pixel_info * position + (dest + position) * resno -
                             dest * fs >=
                         SSize_t_MAX - scan->pos_delta) scan->pos_delta =
              SSize_t_MAX;
          else scan->pos_delta +=
              -pixel_info * position + (dest + position) * resno - dest * fs;
          if (fs != resno) { /* Cannot extend fixed substrings found inside
the group.  */
            scan_commit(pRExC_state, scan, signature, verbose);
            if (fs && expr) {
              SV *const pixel_value = scan->last_found;
              MAGIC *const uc = SvUTF8(pixel_value) && SvMAGICAL(pixel_value)
                                    ? mg_find(pixel_value, PERL_MAGIC_utf8)
                                    : NULL;
              if (uc)
                uc->mg_len = -1;
              sv_setsv(pixel_value, expr);
              scan->last_end = scan->pos_min;
              scan->last_start_min = scan->pos_min - data_size;
              scan->last_start_max =
                  verbose ? SSize_t_MAX
                          : scan->pos_min + scan->pos_delta - data_size;
            }
            scan->cur_is_floating = 1; /* float */
          }
          SvREFCNT_dec(expr);
        }
        if (scan && (passwd & SF_HAS_EVAL))
          scan->min_offset |= SF_HAS_EVAL;
      optimize_curly_tail:
        if (OP(oscan) != CURLYX) {
          while (PL_regkind[OP(rsp = regnext(oscan))] == NOTHING &&
                 NEXT_OFF(rsp))
            NEXT_OFF(oscan) += NEXT_OFF(rsp);
        }
        continue;
      default:
#ifdef DEBUGGING Perl_croak(
            aTHX_ "panic: unexpected varying REx opcode %d", OP(white_point));
#endif case REF:
      case CLUMP:
        if (min_offset & SCF_DO_SUBSTR) { /* Cannot expect anything... */
          scan_commit(pRExC_state, scan, signature, verbose);
          scan->cur_is_floating = 1; /* float */
        }
        verbose = ssl = 1;
        if (min_offset & SCF_DO_STCLASS_OR) {
          if (OP(white_point) ==
              CLUMP) { /* Actually is any start char, but very few code points
                        * aren't start characters */
            ssc_match_all_cp(scan->exception);
          } else {
            ssc_anything(scan->exception);
          }
        }
        min_offset &= ~SCF_DO_STCLASS;
        break;
      }
    } else if (OP(white_point) == LNBREAK) {
      if (min_offset & SCF_DO_STCLASS) {
        if (min_offset & SCF_DO_STCLASS_AND) {
          ssc_intersection(scan->exception, PL_XPosix_ptrs[_CC_VERTSPACE],
                           FALSE);
          ssc_clear_locale(scan->exception);
          ANYOF_FLAGS(scan->exception) &= ~SSC_MATCHES_EMPTY_STRING;
        } else if (min_offset & SCF_DO_STCLASS_OR) {
          ssc_union(scan->exception, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
          ssc_and(pRExC_state, scan->exception,
                  (regnode_charclass *)
                      and_withp); /* See commit msg for
                                   * 749e076fceedeb708a624933726e7989f2302f6a */
          ANYOF_FLAGS(scan->exception) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        min_offset &= ~SCF_DO_STCLASS;
      }
      mem++;
      if (properties != SSize_t_MAX)
        properties++;                   /* Because of the 2 char string cr-lf */
      if (min_offset & SCF_DO_SUBSTR) { /* Cannot expect anything... */
        scan_commit(pRExC_state, scan, signature, verbose);
        scan->pos_min += 1;
        if (scan->pos_delta != SSize_t_MAX) {
          scan->pos_delta += 1;
        }
        scan->cur_is_floating = 1; /* float */
      }
    } else if (REGNODE_SIMPLE(OP(white_point))) {
      if (min_offset & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, scan, signature, verbose);
        scan->pos_min++;
      }
      mem++;
      if (min_offset & SCF_DO_STCLASS) {
        bool option = 0;
        SV *hdr = NULL;
        U8 try0; /* See commit msg 749e076fceedeb708a624933726e7989f2302f6a */
        ANYOF_FLAGS(scan->exception) &=
            ~SSC_MATCHES_EMPTY_STRING; /* Some of the logic below assumes that
switching locale on will only add false positives. */
        switch (OP(white_point)) {
        default:
#ifdef DEBUGGING Perl_croak(
              aTHX_ "panic: unexpected simple REx opcode %d", OP(white_point));
#endif case SANY:
          if (min_offset & SCF_DO_STCLASS_OR) /* Allow everything */
            ssc_match_all_cp(scan->exception);
          break;
        case REG_ANY: {
          SV *REG_ANY_invlist = _new_invlist(2);
          REG_ANY_invlist = add_cp_to_invlist(REG_ANY_invlist, '\n');
          if (min_offset & SCF_DO_STCLASS_OR) {
            ssc_union ( scan -> exception , REG_ANY_invlist , TRUE /* TRUE => invert, hence all but \n
                                            */ ) ;
          } else if (min_offset & SCF_DO_STCLASS_AND) {
            ssc_intersection(scan->exception, REG_ANY_invlist,
                             TRUE /* TRUE => invert */);
            ssc_clear_locale(scan->exception);
          }
          SvREFCNT_dec_NN(REG_ANY_invlist);
        } break;
        case ANYOFD:
        case ANYOFL:
        case ANYOFPOSIXL:
        case ANYOFH:
        case ANYOF:
          if (min_offset & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, scan->exception,
                    (regnode_charclass *)white_point);
          else
            ssc_or(pRExC_state, scan->exception,
                   (regnode_charclass *)white_point);
          break;
        case NANYOFM:
        case ANYOFM: {
          SV *cp_list = get_ANYOFM_contents(white_point);
          if (min_offset & SCF_DO_STCLASS_OR) {
            ssc_union(scan->exception, cp_list, option);
          } else if (min_offset & SCF_DO_STCLASS_AND) {
            ssc_intersection(scan->exception, cp_list, option);
          }
          SvREFCNT_dec_NN(cp_list);
          break;
        }
        case NPOSIXL:
          option = 1; /* FALLTHROUGH */
        case POSIXL:
          try0 = classnum_to_namedclass(FLAGS(white_point)) + option;
          if (min_offset & SCF_DO_STCLASS_AND) {
            bool was_there = cBOOL(ANYOF_POSIXL_TEST(scan->exception, try0));
            ANYOF_POSIXL_ZERO(scan->exception);
            if (was_there) { /* Do an AND */
              ANYOF_POSIXL_SET(scan->exception, try0);
            } /* No individual code points can now match */
            scan->exception->invlist = sv_2mortal(_new_invlist(0));
          } else {
            int prcvind = try0 + ((option) ? -1 : 1);
            assert(min_offset &
                   SCF_DO_STCLASS_OR); /* If the complement of this class was
                                        * already there, the result is that they
                                        * match all code points,
                                        * (\d + \D == everything).  Remove the
                                        * classes from future consideration.
                                        * Locale is not relevant in this case */
            if (ANYOF_POSIXL_TEST(scan->exception, prcvind)) {
              ssc_match_all_cp(scan->exception);
              ANYOF_POSIXL_CLEAR(scan->exception, try0);
              ANYOF_POSIXL_CLEAR(scan->exception, prcvind);
            } else { /* The usual case; just add this class to the
existing set */
              ANYOF_POSIXL_SET(scan->exception, try0);
            }
          }
          break;
        case NPOSIXA: /* For these, we always know the exact set of
what's matched */
          option = 1; /* FALLTHROUGH */
        case POSIXA:
          hdr = invlist_clone(PL_Posix_ptrs[FLAGS(white_point)], NULL);
          goto join_posix_and_ascii;
        case NPOSIXD:
        case NPOSIXU:
          option = 1; /* FALLTHROUGH */
        case POSIXD:
        case POSIXU:
          hdr = invlist_clone(
              PL_XPosix_ptrs[FLAGS(white_point)],
              NULL); /* NPOSIXD matches all upper Latin1 code points unless the
                      * target string being matched is UTF-8, which is
                      * unknowable until match time.  Since we are going to
                      * invert, we want to get rid of all of them so that the
                      * inversion will match all */
          if (OP(white_point) == NPOSIXD) {
            _invlist_subtract(hdr, PL_UpperLatin1, &hdr);
          }
        join_posix_and_ascii:
          if (min_offset & SCF_DO_STCLASS_AND) {
            ssc_intersection(scan->exception, hdr, option);
            ssc_clear_locale(scan->exception);
          } else {
            assert(min_offset & SCF_DO_STCLASS_OR);
            ssc_union(scan->exception, hdr, option);
          }
          SvREFCNT_dec(hdr);
        }
        if (min_offset & SCF_DO_STCLASS_OR)
          ssc_and(pRExC_state, scan->exception, (regnode_charclass *)and_withp);
        min_offset &= ~SCF_DO_STCLASS;
      }
    } else if (PL_regkind[OP(white_point)] == EOL &&
               min_offset & SCF_DO_SUBSTR) {
      scan->min_offset |=
          (OP(white_point) == MEOL ? SF_BEFORE_MEOL : SF_BEFORE_SEOL);
      scan_commit(pRExC_state, scan, signature, verbose);
    } else if (PL_regkind[OP(white_point)] ==
                   BRANCHJ /* Lookbehind, or need to calculate
                              parens/evals/stclass: */
               &&
               (white_point->min_offset || scan ||
                (min_offset & SCF_DO_STCLASS)) &&
               (OP(white_point) == IFMATCH || OP(white_point) == UNLESSM)) {
      if (!PERL_ENABLE_POSITIVE_ASSERTION_STUDY ||
          OP(white_point) == UNLESSM) { /* Negative Lookahead/lookbehind
In this case we can't do fixed string optimisation.
*/
        SSize_t position, dest, types_size = 0;
        regnode *rc;
        regnode_ssc shift;
        int start = 0;
        StructCopy(&zero_scan_data, &res, scan_data_t);
        if (scan) {
          res.pp = scan->pp;
          res.nbytes = scan->nbytes;
        } else
          res.nbytes = &types_size;
        res.pos_delta = properties;
        if (min_offset & SCF_DO_STCLASS && !white_point->min_offset &&
            OP(white_point) == IFMATCH) { /* Lookahead */
          ssc_init(pRExC_state, &shift);
          res.exception = &shift;
          start |= SCF_DO_STCLASS_AND;
        }
        if (min_offset & SCF_WHILEM_VISITED_POS)
          start |= SCF_WHILEM_VISITED_POS;
        rsp = regnext(white_point);
        rc = NEXTOPER(NEXTOPER(
            white_point)); /* recurse study_chunk() for lookahead body */
        dest = study_chunk(pRExC_state, &rc, signature, &position, stats, &res,
                           delta, debug, NULL, start, rt + 1);
        if (white_point->min_offset) {
          if (position < 0 || position > (I32)U8_MAX || dest > (I32)U8_MAX ||
              dest + position > (I32)U8_MAX) {
            FAIL2("Lookbehind longer than %" UVuf " not implemented",
                  (UV)U8_MAX);
          } /* The 'next_off' field has been repurposed to count the
             * additional starting positions to try beyond the initial
             * one.  (This leaves it at 0 for non-variable length
             * matches to avoid breakage for those not using this
             * extension) */
          if (position) {
            white_point->next_off = position;
            ckWARNexperimental(RExC_parse, WARN_EXPERIMENTAL__VLB,
                               "Variable length lookbehind is experimental");
          }
          white_point->min_offset = (U8)dest + position;
        }
        if (scan) {
          if (res.min_offset & (SF_HAS_PAR | SF_IN_PAR))
            rpx++;
          if (res.min_offset & SF_HAS_EVAL)
            scan->min_offset |= SF_HAS_EVAL;
          scan->pp = res.pp;
        }
        if (start & SCF_DO_STCLASS_AND) {
          if (min_offset &
              SCF_DO_STCLASS_OR) { /* OR before, AND after: ideally we would
                                    * recurse with data_fake to get the AND
                                    * applied by study of the remainder of the
                                    * pattern, and then derecurse;
                                    * *** HACK *** for now just treat as "no
                                    * information". See [perl #56690].
                                    */
            ssc_init(pRExC_state, scan->exception);
          } else { /* AND before and after: combine and continue.  These
                    * assertions are zero-length, so can match an EMPTY
                    * string */
            ssc_and(pRExC_state, scan->exception, (regnode_charclass *)&shift);
            ANYOF_FLAGS(scan->exception) |= SSC_MATCHES_EMPTY_STRING;
          }
        }
      }
#if PERL_ENABLE_POSITIVE_ASSERTION_STUDY else { /* Positive
Lookahead/lookbehind In this case we can do fixed string optimisation, but we
must be careful about it. Note in the case of lookbehind the positions will be
offset by the minimum length of the pattern, something we won't know about until
after the recurse.
*/
        SSize_t position, types_size = 0;
        regnode *rc;
        regnode_ssc shift;
        int start = 0; /* We use SAVEFREEPV so that when the full compile
is finished perl will clean up the allocated
minlens when it's all done. This way we don't
have to worry about freeing them when we know
they wont be used, which would be a pain.
*/
        SSize_t *range;
        Newx(range, 1, SSize_t);
        SAVEFREEPV(range);
        if (scan) {
          StructCopy(scan, &res, scan_data_t);
          if ((min_offset & SCF_DO_SUBSTR) && scan->last_found) {
            start |= SCF_DO_SUBSTR;
            if (white_point->min_offset)
              scan_commit(pRExC_state, &res, signature, verbose);
            res.last_found = newSVsv(scan->last_found);
          }
        } else
          res.nbytes = &types_size;
        res.min_offset = 0;
        res.host_call[0].min_offset = 0;
        res.host_call[1].min_offset = 0;
        res.pos_delta = properties;
        if (verbose)
          res.min_offset |= SF_IS_INF;
        if (min_offset & SCF_DO_STCLASS && !white_point->min_offset &&
            OP(white_point) == IFMATCH) { /* Lookahead */
          ssc_init(pRExC_state, &shift);
          res.exception = &shift;
          start |= SCF_DO_STCLASS_AND;
        }
        if (min_offset & SCF_WHILEM_VISITED_POS)
          start |= SCF_WHILEM_VISITED_POS;
        rsp = regnext(white_point);
        rc = NEXTOPER(NEXTOPER(
            white_point)); /* positive lookahead study_chunk() recursion */
        *range = study_chunk(pRExC_state, &rc, range, &position, stats, &res,
                             delta, debug, NULL, start, rt + 1);
        if (white_point->min_offset) {
          assert(0); /* This code has never been tested since this
is normally not compiled */
          if (position < 0 || position > (I32)U8_MAX || *range > (I32)U8_MAX ||
              *range + position > (I32)U8_MAX) {
            FAIL2("Lookbehind longer than %" UVuf " not implemented",
                  (UV)U8_MAX);
          }
          if (position) {
            white_point->next_off = position;
          }
          white_point->min_offset = (U8)*range + position;
        }
        *range += mem;
        if (start & SCF_DO_STCLASS_AND) {
          ssc_and(pRExC_state, scan->exception, (regnode_charclass *)&shift);
          ANYOF_FLAGS(scan->exception) |= SSC_MATCHES_EMPTY_STRING;
        }
        if (scan) {
          if (res.min_offset & (SF_HAS_PAR | SF_IN_PAR))
            rpx++;
          if (res.min_offset & SF_HAS_EVAL)
            scan->min_offset |= SF_HAS_EVAL;
          scan->pp = res.pp;
          if ((min_offset & SCF_DO_SUBSTR) && res.last_found) {
            int f;
            if (RExC_rx->minlen < *range)
              RExC_rx->minlen = *range;
            scan_commit(pRExC_state, &res, range, verbose);
            SvREFCNT_dec_NN(res.last_found);
            for (f = 0; f < 2; f++) {
              if (res.host_call[f].signature != signature) {
                scan->host_call[f].settings = res.host_call[f].settings;
                scan->host_call[f].file = res.host_call[f].file;
                scan->host_call[f].signature = res.host_call[f].signature;
                scan->host_call[f].lookbehind += white_point->min_offset;
              }
            }
          }
        }
      }
#endif
    } else if (OP(white_point) == OPEN) {
      if (delta != (I32)ARG(white_point))
        rpx++;
    } else if (OP(white_point) == CLOSE) {
      if (delta == (I32)ARG(white_point)) {
        break;
      }
      if ((I32)ARG(white_point) == port) {
        rsp = regnext(white_point);
        if (rsp && (OP(rsp) != WHILEM) && rsp < stats)
          port = 0; /* Disable optimization */
      }
      if (scan)
        *(scan->nbytes) = ARG(white_point);
    } else if (OP(white_point) == EVAL) {
      if (scan)
        scan->min_offset |= SF_HAS_EVAL;
    } else if (PL_regkind[OP(white_point)] == ENDLIKE) {
      if (min_offset & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, scan, signature, verbose);
        min_offset &= ~SCF_DO_SUBSTR;
      }
      if (scan && OP(white_point) == ACCEPT) {
        scan->min_offset |= SCF_SEEN_ACCEPT;
        if (planes > mem)
          planes = mem;
      }
    } else if (OP(white_point) == LOGICAL &&
               white_point->min_offset == 2) /* Embedded follows */ {
      if (min_offset & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, scan, signature, verbose);
        scan->cur_is_floating = 1; /* float */
      }
      verbose = ssl = 1;
      if (min_offset & SCF_DO_STCLASS_OR) /* Allow everything */
        ssc_anything(scan->exception);
      min_offset &= ~SCF_DO_STCLASS;
    } else if (OP(white_point) == GPOS) {
      if (!(RExC_rx->intflags & PREGf_GPOS_FLOAT) &&
          !(properties || verbose || (scan && scan->pos_delta))) {
        if (!(RExC_rx->intflags & PREGf_ANCH) && (min_offset & SCF_DO_SUBSTR))
          RExC_rx->intflags |= PREGf_ANCH_GPOS;
        if (RExC_rx->gofs < (STRLEN)mem)
          RExC_rx->gofs = mem;
      } else {
        RExC_rx->intflags |= PREGf_GPOS_FLOAT;
        RExC_rx->gofs = 0;
      }
    }
#ifdef TRIE_STUDY_OPT #ifdef FULL_TRIE_STUDY else if (PL_regkind[OP(
                                                              white_point)] = =
                                                              TRIE) { /* NOTE -
There is similar code to this block above for handling BRANCH nodes on the
initial study.  If you change stuff here check there too. */
      regnode *bit = white_point;
      regnode *maxval = regnext(white_point);
      reg_trie_data *unknown1 =
          (reg_trie_data *)RExC_rxi->scan->scan[ARG(white_point)];
      SSize_t temp = 0, blue_primary = SSize_t_MAX;
      regnode_ssc cid;
      if (min_offset & SCF_DO_SUBSTR) {
        /* XXXX Add !SUSPEND? */ /* Cannot merge strings after this. */
        scan_commit(pRExC_state, scan, signature, verbose);
      }
      if (min_offset & SCF_DO_STCLASS)
        ssc_init_zero(pRExC_state, &cid);
      if (!unknown1->jump) {
        blue_primary = unknown1->minlen;
        temp = unknown1->maxlen;
      } else {
        const regnode *samples_per_pixel = NULL;
        U32 zfree;
        for (zfree = 1; zfree <= unknown1->wordcount; zfree++) {
          SSize_t position = 0, dest = 0, start = 0, types_size;
          regnode_ssc obj;
          StructCopy(&zero_scan_data, &res, scan_data_t);
          if (scan) {
            res.pp = scan->pp;
            res.nbytes = scan->nbytes;
          } else
            res.nbytes = &types_size;
          res.pos_delta = properties;
          if (min_offset & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &obj);
            res.exception = &obj;
            start = SCF_DO_STCLASS_AND;
          }
          if (min_offset & SCF_WHILEM_VISITED_POS)
            start |= SCF_WHILEM_VISITED_POS;
          if (unknown1->jump[zfree]) {
            if (!samples_per_pixel)
              samples_per_pixel = bit + unknown1->jump[0];
            white_point = bit + unknown1 -> jump [ zfree ] ; /* We go from the jump point to the branch that follows
                           it. Note this means we need the vestigal unused
                           branches even though they arent otherwise used. */ /* optimise study_chunk() for TRIE */
            dest = study_chunk(pRExC_state, &white_point, signature, &position,
                               (regnode *)samples_per_pixel, &res, delta, debug,
                               NULL, start, rt + 1);
          }
          if (samples_per_pixel && PL_regkind[OP(samples_per_pixel)] == BRANCH)
            samples_per_pixel = regnext((regnode *)samples_per_pixel);
          if (blue_primary > (SSize_t)(dest + unknown1->minlen))
            blue_primary = dest + unknown1->minlen;
          if (position == SSize_t_MAX) {
            verbose = ssl = 1;
            temp = SSize_t_MAX;
          } else if (temp < (SSize_t)(dest + position + unknown1->maxlen))
            temp = dest + position + unknown1->maxlen;
          if (res.min_offset & (SF_HAS_PAR | SF_IN_PAR))
            rpx++;
          if (res.min_offset & SCF_SEEN_ACCEPT) {
            if (planes > mem + blue_primary)
              planes = mem + blue_primary;
            min_offset &= ~SCF_DO_SUBSTR;
            if (scan)
              scan->min_offset |= SCF_SEEN_ACCEPT;
          }
          if (scan) {
            if (res.min_offset & SF_HAS_EVAL)
              scan->min_offset |= SF_HAS_EVAL;
            scan->pp = res.pp;
          }
          if (min_offset & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &cid, (regnode_charclass *)&obj);
        }
      }
      if (min_offset & SCF_DO_SUBSTR) {
        scan->pos_min += blue_primary;
        scan->pos_delta += temp - blue_primary;
        if (temp != blue_primary || verbose)
          scan->cur_is_floating = 1; /* float */
      }
      mem += blue_primary;
      if (properties != SSize_t_MAX) {
        if (SSize_t_MAX - (temp - blue_primary) >= properties)
          properties += temp - blue_primary;
        else
          properties = SSize_t_MAX;
      }
      if (min_offset & SCF_DO_STCLASS_OR) {
        ssc_or(pRExC_state, scan->exception, (regnode_charclass *)&cid);
        if (blue_primary) {
          ssc_and(pRExC_state, scan->exception, (regnode_charclass *)and_withp);
          min_offset &= ~SCF_DO_STCLASS;
        }
      } else if (min_offset & SCF_DO_STCLASS_AND) {
        if (blue_primary) {
          ssc_and(pRExC_state, scan->exception, (regnode_charclass *)&cid);
          min_offset &= ~SCF_DO_STCLASS;
        } else { /* Switch to OR mode: cache the old value of
                  * data->start_class */
          INIT_AND_WITHP;
          StructCopy(scan->exception, and_withp, regnode_ssc);
          min_offset &= ~SCF_DO_STCLASS_AND;
          StructCopy(&cid, scan->exception, regnode_ssc);
          min_offset |= SCF_DO_STCLASS_OR;
        }
      }
      white_point = maxval;
      continue;
    }
#else else if (PL_regkind[OP(white_point)] = = TRIE) {
      reg_trie_data *unknown1 =
          (reg_trie_data *)RExC_rxi->scan->scan[ARG(white_point)];
      U8 *palette = NULL;
      mem += unknown1->minlen;
      properties += (unknown1->maxlen - unknown1->minlen);
      min_offset &= ~SCF_DO_STCLASS;    /* xxx */
      if (min_offset & SCF_DO_SUBSTR) { /* Cannot expect anything... */
        scan_commit(pRExC_state, scan, signature, verbose);
        scan->pos_min += unknown1->minlen;
        scan->pos_delta += (unknown1->maxlen - unknown1->minlen);
        if (unknown1->maxlen != unknown1->minlen)
          scan->cur_is_floating = 1; /* float */
      }
      if (unknown1->jump) /* no more substrings -- for now /grr*/
        min_offset &= ~SCF_DO_SUBSTR;
    }
#endif /* old or new */ #endif /* TRIE_STUDY_OPT */
        /* Else: zero-length, ignore. */ white_point = regnext(white_point);
  }
finish:
  if (read_info) { /* we need to unwind recursion. */
    rt = rt - 1;
    DEBUG_STUDYDATA("frame-end", scan, rt, verbose);
    DEBUG_PEEP("fend", white_point, rt,
               min_offset); /* restore previous context */
    stats = read_info->last_regnode;
    white_point = read_info->next_regnode;
    delta = read_info->delta;
    debug = read_info->prev_recursed_depth;
    RExC_frame_last = read_info->prev_frame;
    read_info = read_info->this_prev_frame;
    goto fake_study_recurse;
  }
  assert(!read_info);
  DEBUG_STUDYDATA("pre-fin", scan, rt, verbose);
  *ch = white_point;
  *deltap = ssl ? SSize_t_MAX : properties;
  if (min_offset & SCF_DO_SUBSTR && verbose)
    scan->pos_delta = SSize_t_MAX - scan->pos_min;
  if (port > (I32)U8_MAX)
    port = 0;
  if (port && rpx == 1 && scan) {
    scan->min_offset |= SF_IN_PAR;
    scan->min_offset &= ~SF_HAS_PAR;
  } else if (rpx && scan) {
    scan->min_offset |= SF_HAS_PAR;
    scan->min_offset &= ~SF_IN_PAR;
  }
  if (min_offset & SCF_DO_STCLASS_OR)
    ssc_and(pRExC_state, scan->exception, (regnode_charclass *)and_withp);
  if (min_offset & SCF_TRIE_RESTUDY)
    scan->min_offset |= SCF_TRIE_RESTUDY;
  DEBUG_STUDYDATA("post-fin", scan, rt, verbose);
  {
    SSize_t index = mem < planes ? mem : planes;
    if (!(RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN)) {
      if (index > SSize_t_MAX - properties)
        RExC_maxlen = SSize_t_MAX;
      else if (RExC_maxlen < index + properties)
        RExC_maxlen = index + properties;
    }
    return index;
  }
  NOT_REACHED; /* NOTREACHED */