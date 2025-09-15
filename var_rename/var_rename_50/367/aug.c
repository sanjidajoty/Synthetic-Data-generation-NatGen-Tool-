STATIC SSize_t S_study_chunk(
    pTHX_ RExC_state_t *pRExC_state, regnode **max, SSize_t *rsp,
    SSize_t *deltap, regnode *last, scan_data_t *data, I32 stopparen,
    U32 recursed_depth, regnode_ssc *and_withp, U32 flags,
    U32 mod) /* scanp: Start here (read-write). */ /* deltap: Write
                                                      maxlen-minlen here. */
/* last: Stop before this one. */     /* data: string data about the pattern */
/* stopparen: treat close N as END */ /* recursed: which subroutines have we
                                         recursed into */
/* and_withp: Valid if flags & SCF_DO_STCLASS_OR */ {
  dVAR; /* There must be at least this number of characters to match */
  SSize_t min = 0;
  I32 bits = 0, ms;
  regnode *buf_len = *max, *scale;
  SSize_t tile_width = 0;
  int nc = (flags & SCF_DO_SUBSTR) && (data->flags & SF_IS_INF);
  int metadata = 0; /* The studied chunk is infinite */
  I32 timestamp = OP(buf_len) == OPEN ? ARG(buf_len) : 0;
  scan_data_t opacity;
  SV *rqst = NULL;
  regnode *prog = buf_len;
  SSize_t gb = SSize_t_MAX;
  scan_frame *frame = NULL;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_STUDY_CHUNK;
  RExC_study_started = 1;
  Zero(&opacity, 1, scan_data_t);
  if (mod == 0) {
    while (prog && OP(prog) == OPEN)
      prog = regnext(prog);
  }
fake_study_recurse:
  DEBUG_r(RExC_study_chunk_recursed_count++;);
  DEBUG_OPTIMISE_MORE_r({
    Perl_re_indentf(
        aTHX_ "study_chunk stopparen=%ld recursed_count=%lu depth=%lu "
              "recursed_depth=%lu scan=%p last=%p",
        mod, (long)stopparen, (unsigned long)RExC_study_chunk_recursed_count,
        (unsigned long)mod, (unsigned long)recursed_depth, buf_len, last);
    if (recursed_depth) {
      U32 i;
      U32 j;
      for (j = 0; j < recursed_depth; j++) {
        for (i = 0; i < (U32)RExC_total_parens; i++) {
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
        if (j + 1 < recursed_depth) {
          Perl_re_printf(aTHX_ ",");
        }
      }
    }
    Perl_re_printf(aTHX_ "\n");
  });
  while (buf_len && OP(buf_len) != END && buf_len < last) {
    UV min_subtract = 0; /* How mmany chars to subtract from the minimum
node length to get a real minimum (because
the folded version may be shorter) */
    bool unfolded_multi_char = FALSE; /* Peephole optimizer: */
    DEBUG_STUDYDATA("Peep", data, mod, nc);
    DEBUG_PEEP("Peep", buf_len, mod,
               flags); /* The reason we do this here is that we need to deal
                        * with things like
                        * /(?:f)(?:o)(?:o)/ which cant be dealt with by the
                        * normal EXACT parsing code, as each (?:..) is handled
                        * by a different invocation of reg() -- Yves
                        */
    JOIN_EXACT(buf_len, &min_subtract, &unfolded_multi_char, 0); /* Follow the
next-chain of the current node and optimize away all the NOTHINGs from it.  */
    if (OP(buf_len) != CURLYX) {
      const int max = (reg_off_by_arg[OP(buf_len)]
                           ? I32_MAX /* I32 may be smaller than U16 on CRAYs! */
                           : (I32_MAX < U16_MAX ? I32_MAX : U16_MAX));
      int off =
          (reg_off_by_arg[OP(buf_len)] ? ARG(buf_len) : NEXT_OFF(buf_len));
      int noff;
      regnode *pair = buf_len; /* Skip NOTHING and LONGJMP. */
      while ((pair = regnext(pair)) &&
             ((PL_regkind[OP(pair)] == NOTHING && (noff = NEXT_OFF(pair))) ||
              ((OP(pair) == LONGJMP) && (noff = ARG(pair)))) &&
             off + noff < max)
        off += noff;
      if (reg_off_by_arg[OP(buf_len)])
        ARG(buf_len) = off;
      else
        NEXT_OFF(buf_len) = off;
    } /* The principal pseudo-switch.  Cannot be a switch, since we
look into several different things.  */
    if (OP(buf_len) == DEFINEP) {
      SSize_t minlen = 0;
      SSize_t deltanext = 0;
      SSize_t str = 0;
      I32 next_image = SCF_IN_DEFINE;
      StructCopy(&zero_scan_data, &opacity, scan_data_t);
      buf_len = regnext(buf_len);
      assert(OP(buf_len) == IFTHEN);
      DEBUG_PEEP("expect IFTHEN", buf_len, mod, flags);
      opacity.result = &str;
      minlen = *rsp;
      scale = regnext(buf_len);
      buf_len = NEXTOPER(NEXTOPER(buf_len));
      DEBUG_PEEP("scan", buf_len, mod, flags);
      DEBUG_PEEP ( "next" , scale , mod , flags ) ; /* we suppose the run is continuous, last=next...
             * NOTE we dont use the return here! */ /* DEFINEP study_chunk() recursion */
      (void)study_chunk(pRExC_state, &buf_len, &minlen, &deltanext, scale,
                        &opacity, stopparen, recursed_depth, NULL, next_image,
                        mod + 1);
      buf_len = scale;
    } else if (OP(buf_len) == BRANCH || OP(buf_len) == BRANCHJ ||
               OP(buf_len) == IFTHEN) {
      scale = regnext(buf_len);
      ms = OP(buf_len); /* The op(next)==code check below is to see if we
                         * have "BRANCH-BRANCH", "BRANCHJ-BRANCHJ",
                         * "IFTHEN-IFTHEN" IFTHEN is special as it might not
                         * appear in pairs. Not sure whether BRANCH-BRANCHJ is
                         * possible, regardless we dont handle it cleanly. */
      if (OP(scale) == ms ||
          ms == IFTHEN) { /* NOTE - There is similar code to this block below
                           * for handling TRIE nodes on a re-study.  If you
                           * change stuff here check there too. */
        SSize_t max1 = 0, success = SSize_t_MAX, num = 0;
        regnode_ssc accum;
        regnode *const startbranch = buf_len;
        if (flags & SCF_DO_SUBSTR) { /* Cannot merge strings after this. */
          scan_commit(pRExC_state, data, rsp, nc);
        }
        if (flags & SCF_DO_STCLASS)
          ssc_init_zero(pRExC_state, &accum);
        while (OP(buf_len) == ms) {
          SSize_t deltanext, vector, x1;
          I32 next_image = 0;
          regnode_ssc p;
          DEBUG_PEEP("Branch", buf_len, mod, flags);
          num++;
          StructCopy(&zero_scan_data, &opacity, scan_data_t);
          if (data) {
            opacity.whilem_c = data->whilem_c;
            opacity.result = data->result;
          } else
            opacity.result = &x1;
          opacity.pos_delta = tile_width;
          scale = regnext(buf_len);
          buf_len = NEXTOPER(buf_len); /* everything */
          if (ms != BRANCH)            /* everything but BRANCH */
            buf_len = NEXTOPER(buf_len);
          if (flags & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &p);
            opacity.owner = &p;
            next_image = SCF_DO_STCLASS_AND;
          }
          if (flags & SCF_WHILEM_VISITED_POS)
            next_image |= SCF_WHILEM_VISITED_POS;
                /* we suppose the run is continuous, last=next...*/ /* recurse
                                                                       study_chunk()
                                                                       for each
                                                                       BRANCH in
                                                                       an
                                                                       alternation
                                                                     */
          vector = study_chunk(pRExC_state, &buf_len, rsp, &deltanext, scale,
                               &opacity, stopparen, recursed_depth, NULL,
                               next_image, mod + 1);
          if (success > vector)
            success = vector;
          if (deltanext == SSize_t_MAX) {
            nc = metadata = 1;
            max1 = SSize_t_MAX;
          } else if (max1 < vector + deltanext)
            max1 = vector + deltanext;
          buf_len = scale;
          if (opacity.flags & (SF_HAS_PAR | SF_IN_PAR))
            bits++;
          if (opacity.flags & SCF_SEEN_ACCEPT) {
            if (gb > vector)
              gb = min + success;
            flags &= ~SCF_DO_SUBSTR;
            if (data)
              data->flags |= SCF_SEEN_ACCEPT;
          }
          if (data) {
            if (opacity.flags & SF_HAS_EVAL)
              data->flags |= SF_HAS_EVAL;
            data->whilem_c = opacity.whilem_c;
          }
          if (flags & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &accum, (regnode_charclass *)&p);
        }
        if (ms == IFTHEN && num < 2) /* Empty ELSE branch */
          success = 0;
        if (flags & SCF_DO_SUBSTR) {
          data->pos_min += success;
          if (data->pos_delta >= SSize_t_MAX - (max1 - success))
            data->pos_delta = SSize_t_MAX;
          else
            data->pos_delta += max1 - success;
          if (max1 != success || nc)
            data->cur_is_floating = 1;
        }
        min += success;
        if (tile_width == SSize_t_MAX ||
            SSize_t_MAX - tile_width - (max1 - success) < 0)
          tile_width = SSize_t_MAX;
        else
          tile_width += max1 - success;
        if (flags & SCF_DO_STCLASS_OR) {
          ssc_or(pRExC_state, data->owner, (regnode_charclass *)&accum);
          if (success) {
            ssc_and(pRExC_state, data->owner, (regnode_charclass *)and_withp);
            flags &= ~SCF_DO_STCLASS;
          }
        } else if (flags & SCF_DO_STCLASS_AND) {
          if (success) {
            ssc_and(pRExC_state, data->owner, (regnode_charclass *)&accum);
            flags &= ~SCF_DO_STCLASS;
          } else { /* Switch to OR mode: cache the old value of
                    * data->start_class */
            INIT_AND_WITHP;
            StructCopy(data->owner, and_withp, regnode_ssc);
            flags &= ~SCF_DO_STCLASS_AND;
            StructCopy(&accum, data->owner, regnode_ssc);
            flags |= SCF_DO_STCLASS_OR;
          }
        }
        if (PERL_ENABLE_TRIE_OPTIMISATION &&
            OP(startbranch) == BRANCH) { /* demq.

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
          int passwd = 0;
          if (!rqst) {
            rqst = get_sv(RE_TRIE_MAXBUF_NAME, 1);
            if (!SvIOK(rqst))
              sv_setiv(rqst, RE_TRIE_MAXBUF_INIT);
          }
          if (SvIV(rqst) >= 0) {
            regnode *rlvlno;
            regnode *separate = (regnode *)NULL;
            regnode *last = (regnode *)NULL;
            regnode *tail = buf_len;
            U8 tail = 0;
            U32 val = 0; /* var tail is used because there may be a TAIL
regop in the way. Ie, the exacts will point to the
thing following the TAIL, but the last branch will
point at the TAIL. So we advance tail. If we
have nested (?:) we may have to move through several
tails.
*/
            while (OP(tail) == TAIL) { /* this is the TAIL generated by (?:) */
              tail = regnext(tail);
            }
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, tail, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "%s %" UVuf ":%s\n", mod + 1,
                              "Looking for TRIE'able sequences. Tail node is ",
                              (UV)REGNODE_OFFSET(tail),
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
                for (rlvlno = startbranch; rlvlno != buf_len;
                     rlvlno = regnext(rlvlno)) {
              regnode *const noper = NEXTOPER(rlvlno);
              U8 noper_type = OP(noper);
              U8 shdr = TRIE_TYPE(noper_type);
#if defined(DEBUGGING) ||
                  defined(NOJUMPTRIE) regnode *const prefix = regnext(noper);
              U8 noper_next_type = (prefix && prefix < tail) ? OP(prefix) : 0;
              U8 indexes =
                  (prefix && prefix < tail) ? TRIE_TYPE(noper_next_type) : 0;
#endif DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, rlvlno, NULL, pRExC_state);
                Perl_re_indentf(
                    aTHX_ "- %d:%s (%d)", mod + 1, REG_NODE_NUM(rlvlno),
                    SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(rlvlno));
                regprop(RExC_rx, RExC_mysv, noper, NULL, pRExC_state);
                Perl_re_printf(aTHX_ " -> %d:%s", REG_NODE_NUM(noper),
                               SvPV_nolen_const(RExC_mysv));
                if (prefix) {
                  regprop(RExC_rx, RExC_mysv, prefix, NULL, pRExC_state);
                  Perl_re_printf(aTHX_ "\t=> %d:%s\t", REG_NODE_NUM(prefix),
                                 SvPV_nolen_const(RExC_mysv));
                }
                Perl_re_printf(
                    aTHX_
                    "(First==%d,Last==%d,Cur==%d,tt==%s,ntt==%s,nntt==%s)\n",
                    REG_NODE_NUM(separate), REG_NODE_NUM(last),
                    REG_NODE_NUM(rlvlno), PL_reg_name[tail], PL_reg_name[shdr],
                    PL_reg_name[indexes]);
              }); /* Is noper a trieable nodetype that can be merged
                   * with the current trie (if there is one)? */
              if (shdr &&
                  ((shdr == NOTHING) || (tail == NOTHING) ||
                   (tail == shdr)) #ifdef NOJUMPTRIE &&
                  prefix >= tail #endif &&
                  val < U16_MAX) { /* Handle mergable triable node Either we are
                                    * the first node in a new trieable sequence,
                                    * in which case we do some bookkeeping,
                                    * otherwise we update the end pointer. */
                if (!separate) {
                  separate = rlvlno;
                  if (shdr == NOTHING) {
#if !defined(DEBUGGING) && !defined(NOJUMPTRIE)
                                                   regnode *const prefix =
                        regnext(noper);
                    U8 noper_next_type =
                        (prefix && prefix < tail) ? OP(prefix) : 0;
                    U8 indexes =
                        noper_next_type ? TRIE_TYPE(noper_next_type) : 0;
#endif if (indexes) { tail = indexes; }
                    else if (noper_next_type) { /* a NOTHING regop is 1 regop
                                                 * wide. We need at least two
                                                 * for a trie so we can't merge
                                                 * this in */
                      separate = NULL;
                    }
                  } else {
                    tail = shdr;
                  }
                } else {
                  if (tail == NOTHING)
                    tail = shdr;
                  last = rlvlno;
                }
                if (separate)
                  val++;
              }             /* end handle mergable triable node */
              else {        /* handle unmergable node -
                             * noper may either be a triable node which can
                             * not be tried together with the current trie,
                             * or a non triable node */
                if (last) { /* If last is set and trietype is not
                             * NOTHING then we have found at least two
                             * triable branch sequences in a row of a
                             * similar trietype so we can turn them
                             * into a trie. If/when we allow NOTHING to
                             * start a trie sequence this condition
                             * will be required, and it isn't expensive
                             * so we leave it in for now. */
                  if (tail && tail != NOTHING)
                    make_trie(pRExC_state, startbranch, separate, rlvlno, tail,
                              val, tail, mod + 1);
                  last = NULL; /* note: we clear/update
first, trietype etc below,
so we dont do it here */
                }
                if (shdr #ifdef NOJUMPTRIE &&
                    prefix >= tail #endif) { /* noper is triable, so we can
                                              * start a new trie sequence */
                  val = 1;
                  separate = rlvlno;
                  tail = shdr;
                } else if (separate) { /* if we already saw a first but the
                                        * current node is not triable then we
                                        * have to reset the first information.
                                        */
                  val = 0;
                  separate = NULL;
                  tail = 0;
                }
              } /* end handle unmergable node */
            }   /* loop over branches */
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, rlvlno, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "- %s (%d) <SCAN FINISHED> ", mod + 1,
                              SvPV_nolen_const(RExC_mysv),
                              REG_NODE_NUM(rlvlno));
              Perl_re_printf(aTHX_ "(First==%d, Last==%d, Cur==%d, tt==%s)\n",
                             REG_NODE_NUM(separate), REG_NODE_NUM(last),
                             REG_NODE_NUM(rlvlno), PL_reg_name[tail]);
            });
            if (last && tail) {
              if (tail != NOTHING) { /* the last branch of the sequence was part
                                      * of a trie, so we have to construct it
                                      * here outside of the loop */
                passwd = make_trie(pRExC_state, startbranch, separate, buf_len,
                                   tail, val, tail, mod + 1);
#ifdef TRIE_STUDY_OPT if (((passwd == MADE_EXACT_TRIE &&
                                            startbranch == separate) ||
                                           (prog == separate)) &&
                                          mod == 0) {
                  flags |= SCF_TRIE_RESTUDY;
                  if (startbranch == separate && buf_len >= tail) {
                    RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
                  }
                }
#endif
              } else { /* at this point we know whatever we have is a
                        * NOTHING sequence/branch AND if 'startbranch'
                        * is 'first' then we can turn the whole thing
                        * into a NOTHING
                        */
                if (startbranch == separate) {
                  regnode *opt; /* the entire thing is a NOTHING sequence,
                                 * something like this: (?:|) So we can
                                 * turn it into a plain NOTHING op. */
                  DEBUG_TRIE_COMPILE_r({
                    regprop(RExC_rx, RExC_mysv, rlvlno, NULL, pRExC_state);
                    Perl_re_indentf(
                        aTHX_ "- %s (%d) <NOTHING BRANCH SEQUENCE>\n", mod + 1,
                        SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(rlvlno));
                  });
                  OP(startbranch) = NOTHING;
                  NEXT_OFF(startbranch) = tail - startbranch;
                  for (opt = startbranch + 1; opt < tail; opt++)
                    OP(opt) = OPTIMIZED;
                }
              }
            }                     /* end if ( last) */
          }                       /* TRIE_MAXBUF is non zero */
        }                         /* do trie */
      } else if (ms == BRANCHJ) { /* single branch is optimized. */
        buf_len = NEXTOPER(NEXTOPER(buf_len));
      } else /* single branch is optimized. */
        buf_len = NEXTOPER(buf_len);
      continue;
    } else if (OP(buf_len) == SUSPEND || OP(buf_len) == GOSUB) {
      I32 paren = 0;
      regnode *number_colors = NULL;
      regnode *end = NULL;
      U32 i = recursed_depth;
      if (OP(buf_len) !=
          SUSPEND) { /* GOSUB */ /* Do setup, note this code has side effects
                                  * beyond the rest of this block. Specifically
                                  * setting RExC_recurse[] must happen at least
                                  * once during study_chunk(). */
        paren = ARG(buf_len);
        RExC_recurse[ARG2L(buf_len)] = buf_len;
        number_colors = REGNODE_p(RExC_open_parens[paren]);
        end =
            REGNODE_p(RExC_close_parens[paren]); /* NOTE we MUST always execute
                                                  * the above code, even if we
                                                  * do nothing with a GOSUB */
        if ((flags & SCF_IN_DEFINE) ||
            ((metadata || nc || (data && data->flags & SF_IS_INF)) &&
             ((flags & (SCF_DO_STCLASS | SCF_DO_SUBSTR)) == 0))) {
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
          buf_len = regnext(buf_len);
          continue;
        }
        if (!recursed_depth ||
            !PAREN_TEST(
                RExC_study_chunk_recursed +
                    ((recursed_depth - 1) * RExC_study_chunk_recursed_bytes),
                paren)) { /* it is quite possible that there are more efficient
                           * ways to do this. We maintain a bitmap per level of
                           * recursion of which patterns we have entered so we
                           * can detect if a pattern creates a possible infinite
                           * loop. When we recurse down a level we copy the
                           * previous levels bitmap down. When we are at
                           * recursion level 0 we zero the top level bitmap. It
                           * would be nice to implement a different more
                           * efficient way of doing this. In particular the top
                           * level bitmap may be unnecessary.
                           */
          if (!recursed_depth) {
            Zero(RExC_study_chunk_recursed, RExC_study_chunk_recursed_bytes,
                 U8);
          } else {
            Copy(RExC_study_chunk_recursed +
                     ((recursed_depth - 1) * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed +
                     (recursed_depth * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed_bytes, U8);
          } /* we havent recursed into this paren yet, so recurse into it */
          DEBUG_STUDYDATA("gosub-set", data, mod, nc);
          PAREN_SET(RExC_study_chunk_recursed +
                        (recursed_depth * RExC_study_chunk_recursed_bytes),
                    paren);
          i = recursed_depth + 1;
        } else {
          DEBUG_STUDYDATA(
              "gosub-inf", data, mod,
              nc); /* some form of infinite recursion, assume infinite length
                    * */
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, rsp, nc);
            data->cur_is_floating = 1;
          }
          nc = metadata = 1;
          if (flags & SCF_DO_STCLASS_OR) /* Allow everything */
            ssc_anything(data->owner);
          flags &= ~SCF_DO_STCLASS;
          number_colors = NULL; /* reset start so we dont recurse later on. */
        }
      } else {
        paren = stopparen;
        number_colors = buf_len + 2;
        end = regnext(buf_len);
      }
      if (number_colors) {
        scan_frame *prev;
        assert(end);
        if (!RExC_frame_last) {
          Newxz(prev, 1, scan_frame);
          SAVEDESTRUCTOR_X(S_unwind_scan_frames, prev);
          RExC_frame_head = prev;
          RExC_frame_count++;
        } else if (!RExC_frame_last->next_frame) {
          Newxz(prev, 1, scan_frame);
          RExC_frame_last->next_frame = prev;
          prev->prev_frame = RExC_frame_last;
          RExC_frame_count++;
        } else {
          prev = RExC_frame_last->next_frame;
        }
        RExC_frame_last = prev;
        prev->next_regnode = regnext(buf_len);
        prev->last_regnode = last;
        prev->stopparen = stopparen;
        prev->prev_recursed_depth = recursed_depth;
        prev->this_prev_frame = frame;
        DEBUG_STUDYDATA("frame-new", data, mod, nc);
        DEBUG_PEEP("fnew", buf_len, mod, flags);
        frame = prev;
        buf_len = number_colors;
        stopparen = paren;
        last = end;
        mod = mod + 1;
        recursed_depth = i;
        continue;
      }
    } else if (OP(buf_len) == EXACT || OP(buf_len) == EXACT_ONLY8 ||
               OP(buf_len) == EXACTL) {
      SSize_t argc = STR_LEN(buf_len);
      UV uc;
      assert(argc);
      if (UTF) {
        const U8 *const s = (U8 *)STRING(buf_len);
        uc = utf8_to_uvchr_buf(s, s + argc, NULL);
        argc = utf8_length(s, s + argc);
      } else {
        uc = *((U8 *)STRING(buf_len));
      }
      min += argc;
      if (flags &
          SCF_DO_SUBSTR) { /* Update longest substr. */ /* The code below
prefers earlier match for fixed offset, later match for variable offset.  */
        if (data->last_end == -1) { /* Update the start info. */
          data->last_start_min = data->pos_min;
          data->last_start_max =
              nc ? SSize_t_MAX : data->pos_min + data->pos_delta;
        }
        sv_catpvn(data->duration, STRING(buf_len), STR_LEN(buf_len));
        if (UTF)
          SvUTF8_on(data->duration);
        {
          SV *const sv = data->duration;
          MAGIC *const mg =
              SvUTF8(sv) && SvMAGICAL(sv) ? mg_find(sv, PERL_MAGIC_utf8) : NULL;
          if (mg && mg->mg_len >= 0)
            mg->mg_len += utf8_length((U8 *)STRING(buf_len),
                                      (U8 *)STRING(buf_len) + STR_LEN(buf_len));
        }
        data->last_end = data->pos_min + argc;
        data->pos_min += argc; /* As in the first entry. */
        data->flags &= ~SF_BEFORE_EOL;
      } /* ANDing the code point leaves at most it, and not in locale, and
         * can't match null string */
      if (flags & SCF_DO_STCLASS_AND) {
        ssc_cp_and(data->owner, uc);
        ANYOF_FLAGS(data->owner) &= ~SSC_MATCHES_EMPTY_STRING;
        ssc_clear_locale(data->owner);
      } else if (flags & SCF_DO_STCLASS_OR) {
        ssc_add_cp(data->owner, uc);
        ssc_and(pRExC_state, data->owner,
                (regnode_charclass *)
                    and_withp); /* See commit msg
                                   749e076fceedeb708a624933726e7989f2302f6a */
        ANYOF_FLAGS(data->owner) &= ~SSC_MATCHES_EMPTY_STRING;
      }
      flags &= ~SCF_DO_STCLASS;
    } else if (PL_regkind[OP(buf_len)] ==
               EXACT) { /* But OP != EXACT!, so is EXACTFish */
      SSize_t argc = STR_LEN(buf_len);
      const U8 *s = (U8 *)STRING(
          buf_len); /* Search for fixed substrings supports EXACT only. */
      if (flags & SCF_DO_SUBSTR) {
        assert(data);
        scan_commit(pRExC_state, data, rsp, nc);
      }
      if (UTF) {
        argc = utf8_length(s, s + argc);
      }
      if (unfolded_multi_char) {
        RExC_seen |= REG_UNFOLDED_MULTI_SEEN;
      }
      min += argc - min_subtract;
      assert(min >= 0);
      tile_width += min_subtract;
      if (flags & SCF_DO_SUBSTR) {
        data->pos_min += argc - min_subtract;
        if (data->pos_min < 0) {
          data->pos_min = 0;
        }
        data->pos_delta += min_subtract;
        if (min_subtract) {
          data->cur_is_floating = 1; /* float */
        }
      }
      if (flags & SCF_DO_STCLASS) {
        SV *EXACTF_invlist = _make_exactf_invlist(pRExC_state, buf_len);
        assert(EXACTF_invlist);
        if (flags & SCF_DO_STCLASS_AND) {
          if (OP(buf_len) != EXACTFL)
            ssc_clear_locale(data->owner);
          ANYOF_FLAGS(data->owner) &= ~SSC_MATCHES_EMPTY_STRING;
          ANYOF_POSIXL_ZERO(data->owner);
          ssc_intersection(data->owner, EXACTF_invlist, FALSE);
        } else { /* SCF_DO_STCLASS_OR */
          ssc_union(data->owner, EXACTF_invlist, FALSE);
          ssc_and(pRExC_state, data->owner,
                  (regnode_charclass *)
                      and_withp); /* See commit msg
                                     749e076fceedeb708a624933726e7989f2302f6a */
          ANYOF_FLAGS(data->owner) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        flags &= ~SCF_DO_STCLASS;
        SvREFCNT_dec(EXACTF_invlist);
      }
    } else if (REGNODE_VARIES(OP(buf_len))) {
      SSize_t pdev, maxcount, vector, deltanext, pos_before = 0;
      I32 fl = 0, next_image = flags;
      regnode *const property = buf_len;
      regnode_ssc p;
      regnode_ssc *oclass = NULL;
      I32 t = 0;
      switch (PL_regkind[OP(buf_len)]) {
      case WHILEM: /* End of (?:...)* . */
        buf_len = NEXTOPER(buf_len);
        goto finish;
      case PLUS:
        if (flags & (SCF_DO_SUBSTR | SCF_DO_STCLASS)) {
          scale = NEXTOPER(buf_len);
          if (OP(scale) == EXACT || OP(scale) == EXACT_ONLY8 ||
              OP(scale) == EXACTL || (flags & SCF_DO_STCLASS)) {
            pdev = 1;
            maxcount = REG_INFTY;
            scale = regnext(buf_len);
            buf_len = NEXTOPER(buf_len);
            goto do_curly;
          }
        }
        if (flags & SCF_DO_SUBSTR)
          data->pos_min++;
        min++; /* FALLTHROUGH */
      case STAR:
        scale = NEXTOPER(
            buf_len); /* This temporary node can now be turned into EXACTFU, and
                       * must, as regexec.c doesn't handle it */
        if (OP(scale) == EXACTFU_S_EDGE) {
          OP(scale) = EXACTFU;
        }
        if (STR_LEN(scale) == 1 && isALPHA_A(*STRING(scale)) &&
            (OP(scale) == EXACTFAA ||
             (OP(scale) == EXACTFU &&
              !HAS_NONLATIN1_SIMPLE_FOLD_CLOSURE(
                  *STRING(scale))))) { /* These differ in just one bit */
          U8 mask = ~('A' ^ 'a');
          assert(isALPHA_A(
              *STRING(scale))); /* Then replace it by an ANYOFM node, with
                                 * the mask set to the complement of the
                                 * bit that differs between upper and lower
                                 * case, and the lowest code point of the
                                 * pair (which the '&' forces) */
          OP(scale) = ANYOFM;
          ARG_SET(scale, *STRING(scale) & mask);
          FLAGS(scale) = mask;
        }
        if (flags & SCF_DO_STCLASS) {
          pdev = 0;
          maxcount = REG_INFTY;
          scale = regnext(buf_len);
          buf_len = NEXTOPER(buf_len);
          goto do_curly;
        }
        if (flags & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, data, rsp,
                      nc);           /* Cannot extend fixed substrings */
          data->cur_is_floating = 1; /* float */
        }
        nc = metadata = 1;
        buf_len = regnext(buf_len);
        goto optimize_curly_tail;
      case CURLY:
        if (stopparen > 0 && (OP(buf_len) == CURLYN || OP(buf_len) == CURLYM) &&
            (buf_len->flags == stopparen)) {
          pdev = 1;
          maxcount = 1;
        } else {
          pdev = ARG1(buf_len);
          maxcount = ARG2(buf_len);
        }
        scale = regnext(buf_len);
        if (OP(buf_len) == CURLYX) {
          I32 ops = (data ? *(data->result) : 0);
          buf_len->flags = ((ops <= (I32)U8_MAX) ? (U8)ops : U8_MAX);
        }
        buf_len = NEXTOPER(buf_len) + EXTRA_STEP_2ARGS;
        t = (OP(buf_len) == EVAL);
      do_curly:
        if (flags & SCF_DO_SUBSTR) {
          if (pdev == 0)
            scan_commit(pRExC_state, data, rsp,
                        nc); /* Cannot extend fixed substrings */
          pos_before = data->pos_min;
        }
        if (data) {
          fl = data->flags;
          data->flags &= ~(SF_HAS_PAR | SF_IN_PAR | SF_HAS_EVAL);
          if (nc)
            data->flags |= SF_IS_INF;
        }
        if (flags & SCF_DO_STCLASS) {
          ssc_init(pRExC_state, &p);
          oclass = data->owner;
          data->owner = &p;
          next_image |= SCF_DO_STCLASS_AND;
          next_image &= ~SCF_DO_STCLASS_OR;
        } /* Exclude from super-linear cache processing any {n,m}
regops for which the combination of input pos and regex
pos is not enough information to determine if a match
will be possible.

For example, in the regex /foo(bar\s*){4,8}baz/ with the
regex pos at the \s*, the prospects for a match depend not
only on the input position but also on how many (bar\s*)
repeats into the {4,8} we are. */
        if ((pdev > 1) || (maxcount > 1 && maxcount != REG_INFTY))
          next_image &= ~SCF_WHILEM_VISITED_POS;
              /* This will finish on WHILEM, setting scan, or on NULL: */ /* recurse
                                                                             study_chunk()
                                                                             on
                                                                             loop
                                                                             bodies
                                                                           */
        vector = study_chunk(
            pRExC_state, &buf_len, rsp, &deltanext, last, data, stopparen,
            recursed_depth, NULL,
            (pdev == 0 ? (next_image & ~SCF_DO_SUBSTR) : next_image), mod + 1);
        if (flags & SCF_DO_STCLASS)
          data->owner = oclass;
        if (pdev == 0 || vector == 0) {
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, data->owner, (regnode_charclass *)&p);
          } else if (flags &
                     SCF_DO_STCLASS_AND) { /* Switch to OR mode: cache the old
                                            * value of data->start_class */
            INIT_AND_WITHP;
            StructCopy(data->owner, and_withp, regnode_ssc);
            flags &= ~SCF_DO_STCLASS_AND;
            StructCopy(&p, data->owner, regnode_ssc);
            flags |= SCF_DO_STCLASS_OR;
            ANYOF_FLAGS(data->owner) |= SSC_MATCHES_EMPTY_STRING;
          }
        } else { /* Non-zero len */
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, data->owner, (regnode_charclass *)&p);
            ssc_and(pRExC_state, data->owner, (regnode_charclass *)and_withp);
          } else if (flags & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, data->owner, (regnode_charclass *)&p);
          flags &= ~SCF_DO_STCLASS;
        }
        if (!buf_len) /* It was not CURLYX, but CURLY. */
          buf_len = scale;
        if (((flags & (SCF_TRIE_DOING_RESTUDY | SCF_DO_SUBSTR)) ==
             SCF_DO_SUBSTR) /* ? quantifier ok, except for (?{ ... }) */
            && (t || !(pdev == 0 && maxcount == 1)) && (vector == 0) &&
            (deltanext == 0) && data &&
            !(data->flags & (SF_HAS_PAR | SF_IN_PAR)) &&
            maxcount <= REG_INFTY / 3) /* Complement check for big
count */ {
          _WARN_HELPER(
              RExC_precomp_end, packWARN(WARN_REGEXP),
              Perl_ck_warner(aTHX_ packWARN(WARN_REGEXP),
                             "Quantifier unexpected on zero-length expression "
                             "in regex m/%" UTF8f "/",
                             UTF8fARG(UTF, RExC_precomp_end - RExC_precomp,
                                      RExC_precomp)));
        }
        min += vector * pdev;
        metadata |= deltanext == SSize_t_MAX ||
                    (maxcount == REG_INFTY && vector + deltanext > 0);
        nc |= metadata;
        if (nc) {
          tile_width = SSize_t_MAX;
        } else {
          tile_width += (vector + deltanext) * maxcount - vector * pdev;
        } /* Try powerful optimization CURLYX => CURLYN. */
        if (OP(property) == CURLYX && data && data->flags & SF_IN_PAR &&
            !(data->flags & SF_HAS_EVAL) && !deltanext &&
            vector == 1) { /* Try to optimize to CURLYN.  */
          regnode *text = NEXTOPER(property) + EXTRA_STEP_2ARGS;
          regnode *const nxt1 = text;
#ifdef DEBUGGING regnode *position;
#endif /* Skip open. */ text = regnext(text);
          if (!REGNODE_SIMPLE(OP(text)) &&
              !(PL_regkind[OP(text)] == EXACT && STR_LEN(text) == 1))
            goto nogo;
#ifdef DEBUGGING position = text;
#endif text = regnext(text);
          if (OP(text) != CLOSE)
            goto nogo;
          if (RExC_open_parens) { /*open->CURLYM*/
            RExC_open_parens[ARG(nxt1)] =
                REGNODE_OFFSET(property); /*close->while*/
            RExC_close_parens[ARG(nxt1)] = REGNODE_OFFSET(text) + 2;
          } /* Now we know that nxt2 is the only contents: */
          property->flags = (U8)ARG(text);
          OP(property) = CURLYN;
          OP(nxt1) = NOTHING;                        /* was OPEN. */
#ifdef DEBUGGING OP(nxt1 + 1) = OPTIMIZED; /* was count. */
          NEXT_OFF(nxt1 + 1) = 0;                    /* just for consistency. */
          NEXT_OFF(position) = 0;   /* just for consistency with CURLY. */
          OP(text) = OPTIMIZED;     /* was CLOSE. */
          OP(text + 1) = OPTIMIZED; /* was count. */
          NEXT_OFF(text + 1) = 0;   /* just for consistency. */
#endif
        }
      nogo: /* Try optimization CURLYX => CURLYM. */
        if (OP(property) == CURLYX && data && !(data->flags & SF_HAS_PAR) &&
            !(data->flags & SF_HAS_EVAL) &&
            !deltanext /* atom is fixed width */ &&
            vector !=
                0 /* CURLYM can't handle zero width */ /* Nor characters whose
                                                        * fold at run-time may
                                                        * be multi-character */
            && !(RExC_seen & REG_UNFOLDED_MULTI_SEEN)) {
          /* XXXX How to optimize if data == 0? */ /* Optimize to a simpler
                                                      form.  */
          regnode *text = NEXTOPER(property) + EXTRA_STEP_2ARGS; /* OPEN */
          regnode *position;
          OP(property) = CURLYM;
          while ((position = regnext(text)) /* skip over embedded stuff*/ &&
                 (OP(position) != WHILEM))
            text = position;
          OP(position) = SUCCEED;
              /* Whas WHILEM */ /* Need to optimize away parenths. */
          if ((data->flags & SF_IN_PAR) &&
              OP(text) == CLOSE) { /* Set the parenth number.  */
            regnode *nxt1 = NEXTOPER(property) + EXTRA_STEP_2ARGS; /* OPEN*/
            property->flags = (U8)ARG(text);
            if (RExC_open_parens) { /*open->CURLYM*/
              RExC_open_parens[ARG(nxt1)] =
                  REGNODE_OFFSET(property); /*close->NOTHING*/
              RExC_close_parens[ARG(nxt1)] = REGNODE_OFFSET(position) + 1;
            }
            OP(nxt1) = OPTIMIZED;                      /* was OPEN. */
            OP(text) = OPTIMIZED;                      /* was CLOSE. */
#ifdef DEBUGGING OP(nxt1 + 1) = OPTIMIZED; /* was count. */
            OP(text + 1) = OPTIMIZED;                  /* was count. */
            NEXT_OFF(nxt1 + 1) = 0; /* just for consistency. */
            NEXT_OFF(text + 1) = 0; /* just for consistency. */
#endif #if 0 while (nxt1 && (OP(nxt1) != WHILEM)) {
              regnode *nnxt = regnext(nxt1);
              if (nnxt == text) {
                if (reg_off_by_arg[OP(nxt1)])
                  ARG_SET(nxt1, position - nxt1);
                else if (position - nxt1 < U16_MAX)
                  NEXT_OFF(nxt1) = position - nxt1;
                else
                  OP(text) = NOTHING; /* Cannot beautify */
              }
              nxt1 = nnxt;
            }
#endif /* Optimize again: */ /* recurse study_chunk() on optimised
                                            CURLYX => CURLYM */
                study_chunk(pRExC_state, &nxt1, rsp, &deltanext, text, NULL,
                            stopparen, recursed_depth, NULL, 0, mod + 1);
          } else
            property->flags = 0;
        } else if ((OP(property) == CURLYX) &&
                   (flags & SCF_WHILEM_VISITED_POS) /* See the comment on a
similar expression above. However, this time it's not a subexpression we care
about, but the expression itself. */
                   && (maxcount == REG_INFTY) && data) {
          /* This stays as CURLYX, we can put the count/of pair. */ /* Find
                                                                       WHILEM
                                                                       (as in
                                                                       regexec.c)
                                                                     */
          regnode *text = property + NEXT_OFF(property);
          if (OP(PREVOPER(text)) == NOTHING) /* LONGJMP */
            text += ARG(text);
          text = PREVOPER(text);
          if (text->flags &
              0xf) { /* we've already set whilem count on this node */
          } else if (++data->whilem_c < 16) {
            assert(data->whilem_c <= RExC_whilem_seen);
            text->flags =
                (U8)(data->whilem_c | (RExC_whilem_seen << 4)); /* On WHILEM */
          }
        }
        if (data && fl & (SF_HAS_PAR | SF_IN_PAR))
          bits++;
        if (flags & SCF_DO_SUBSTR) {
          SV *args = NULL;
          STRLEN one = 0;
          int counted = pdev != 0;
          if (data->last_end > 0 && pdev != 0) { /* Ends with a
string. */
            SSize_t b = pos_before >= data->last_start_min
                            ? pos_before
                            : data->last_start_min;
            STRLEN argc;
            const char *const s = SvPV_const(data->duration, argc);
            SSize_t number = b - data->last_start_min;
            assert(number >= 0);
            if (UTF)
              number = utf8_hop_forward((U8 *)s, number,
                                        (U8 *)SvEND(data->duration)) -
                       (U8 *)s;
            argc -= number; /* Get the added string: */
            args = newSVpvn_utf8(s + number, argc, UTF);
            one =
                UTF ? utf8_length((U8 *)(s + number), (U8 *)(s + number + argc))
                    : argc;
            if (deltanext == 0 &&
                pos_before == b) { /* What was added is a constant string */
              if (pdev > 1) {
                SvGROW(args, (pdev * argc) + 1);
                repeatcpy(SvPVX(args) + argc, SvPVX_const(args), argc,
                          pdev - 1);
                SvCUR_set(args, SvCUR(args) * pdev); /* Add additional parts. */
                SvCUR_set(data->duration, SvCUR(data->duration) - argc);
                sv_catsv(data->duration, args);
                {
                  SV *sv = data->duration;
                  MAGIC *mg = SvUTF8(sv) && SvMAGICAL(sv)
                                  ? mg_find(sv, PERL_MAGIC_utf8)
                                  : NULL;
                  if (mg && mg->mg_len >= 0)
                    mg->mg_len += one * (pdev - 1);
                }
                one *= pdev;
                data->last_end += argc * (pdev - 1);
              }
            } else { /* start offset must point into the last copy */
              data->last_start_min += vector * (pdev - 1);
              data->last_start_max =
                  nc ? SSize_t_MAX
                     : data->last_start_max +
                           (maxcount - 1) * (vector + data->pos_delta);
            }
          } /* It is counted once already... */
          data->pos_min += vector * (pdev - counted);
#if 0 Perl_re_printf(aTHX_ "counted=%" UVuf " deltanext=%" UVuf
                                     " SSize_t_MAX=%" UVuf " minnext=%" UVuf
                                     " maxcount=%" UVuf " mincount=%" UVuf "\n",
                               (UV)counted, (UV)deltanext, (UV)SSize_t_MAX,
                               (UV)vector, (UV)maxcount, (UV)pdev);
          if (deltanext != SSize_t_MAX)
            Perl_re_printf(aTHX_ "LHS=%" UVuf " RHS=%" UVuf "\n",
                           (UV)(-counted * deltanext +
                                (vector + deltanext) * maxcount -
                                vector * pdev),
                           (UV)(SSize_t_MAX - data->pos_delta));
#endif if (deltanext == SSize_t_MAX ||
                     -counted * deltanext + (vector + deltanext) * maxcount -
                             vector * pdev >=
                         SSize_t_MAX - data->pos_delta) data->pos_delta =
              SSize_t_MAX;
          else data->pos_delta += -counted * deltanext +
                                  (vector + deltanext) * maxcount -
                                  vector * pdev;
          if (pdev != maxcount) { /* Cannot extend fixed substrings found inside
the group.  */
            scan_commit(pRExC_state, data, rsp, nc);
            if (pdev && args) {
              SV *const sv = data->duration;
              MAGIC *const mg = SvUTF8(sv) && SvMAGICAL(sv)
                                    ? mg_find(sv, PERL_MAGIC_utf8)
                                    : NULL;
              if (mg)
                mg->mg_len = -1;
              sv_setsv(sv, args);
              data->last_end = data->pos_min;
              data->last_start_min = data->pos_min - one;
              data->last_start_max =
                  nc ? SSize_t_MAX : data->pos_min + data->pos_delta - one;
            }
            data->cur_is_floating = 1; /* float */
          }
          SvREFCNT_dec(args);
        }
        if (data && (fl & SF_HAS_EVAL))
          data->flags |= SF_HAS_EVAL;
      optimize_curly_tail:
        if (OP(property) != CURLYX) {
          while (PL_regkind[OP(scale = regnext(property))] == NOTHING &&
                 NEXT_OFF(scale))
            NEXT_OFF(property) += NEXT_OFF(scale);
        }
        continue;
      default:
#ifdef DEBUGGING Perl_croak(
            aTHX_ "panic: unexpected varying REx opcode %d", OP(buf_len));
#endif case REF:
      case CLUMP:
        if (flags & SCF_DO_SUBSTR) { /* Cannot expect anything... */
          scan_commit(pRExC_state, data, rsp, nc);
          data->cur_is_floating = 1; /* float */
        }
        nc = metadata = 1;
        if (flags & SCF_DO_STCLASS_OR) {
          if (OP(buf_len) ==
              CLUMP) { /* Actually is any start char, but very few code points
                        * aren't start characters */
            ssc_match_all_cp(data->owner);
          } else {
            ssc_anything(data->owner);
          }
        }
        flags &= ~SCF_DO_STCLASS;
        break;
      }
    } else if (OP(buf_len) == LNBREAK) {
      if (flags & SCF_DO_STCLASS) {
        if (flags & SCF_DO_STCLASS_AND) {
          ssc_intersection(data->owner, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
          ssc_clear_locale(data->owner);
          ANYOF_FLAGS(data->owner) &= ~SSC_MATCHES_EMPTY_STRING;
        } else if (flags & SCF_DO_STCLASS_OR) {
          ssc_union(data->owner, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
          ssc_and(pRExC_state, data->owner,
                  (regnode_charclass *)
                      and_withp); /* See commit msg for
                                   * 749e076fceedeb708a624933726e7989f2302f6a */
          ANYOF_FLAGS(data->owner) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        flags &= ~SCF_DO_STCLASS;
      }
      min++;
      if (tile_width != SSize_t_MAX)
        tile_width++;              /* Because of the 2 char string cr-lf */
      if (flags & SCF_DO_SUBSTR) { /* Cannot expect anything... */
        scan_commit(pRExC_state, data, rsp, nc);
        data->pos_min += 1;
        if (data->pos_delta != SSize_t_MAX) {
          data->pos_delta += 1;
        }
        data->cur_is_floating = 1; /* float */
      }
    } else if (REGNODE_SIMPLE(OP(buf_len))) {
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, data, rsp, nc);
        data->pos_min++;
      }
      min++;
      if (flags & SCF_DO_STCLASS) {
        bool context = 0;
        SV *my_invlist = NULL;
        U8 ssl; /* See commit msg 749e076fceedeb708a624933726e7989f2302f6a */
        ANYOF_FLAGS(data->owner) &= ~SSC_MATCHES_EMPTY_STRING; /* Some of the
logic below assumes that switching locale on will only add false positives. */
        switch (OP(buf_len)) {
        default:
#ifdef DEBUGGING Perl_croak(
              aTHX_ "panic: unexpected simple REx opcode %d", OP(buf_len));
#endif case SANY:
          if (flags & SCF_DO_STCLASS_OR) /* Allow everything */
            ssc_match_all_cp(data->owner);
          break;
        case REG_ANY: {
          SV *REG_ANY_invlist = _new_invlist(2);
          REG_ANY_invlist = add_cp_to_invlist(REG_ANY_invlist, '\n');
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_union ( data -> owner , REG_ANY_invlist , TRUE /* TRUE => invert, hence all but \n
                                            */ ) ;
          } else if (flags & SCF_DO_STCLASS_AND) {
            ssc_intersection(data->owner, REG_ANY_invlist,
                             TRUE /* TRUE => invert */);
            ssc_clear_locale(data->owner);
          }
          SvREFCNT_dec_NN(REG_ANY_invlist);
        } break;
        case ANYOFD:
        case ANYOFL:
        case ANYOFPOSIXL:
        case ANYOFH:
        case ANYOF:
          if (flags & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, data->owner, (regnode_charclass *)buf_len);
          else
            ssc_or(pRExC_state, data->owner, (regnode_charclass *)buf_len);
          break;
        case NANYOFM:
        case ANYOFM: {
          SV *cp_list = get_ANYOFM_contents(buf_len);
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_union(data->owner, cp_list, context);
          } else if (flags & SCF_DO_STCLASS_AND) {
            ssc_intersection(data->owner, cp_list, context);
          }
          SvREFCNT_dec_NN(cp_list);
          break;
        }
        case NPOSIXL:
          context = 1; /* FALLTHROUGH */
        case POSIXL:
          ssl = classnum_to_namedclass(FLAGS(buf_len)) + context;
          if (flags & SCF_DO_STCLASS_AND) {
            bool was_there = cBOOL(ANYOF_POSIXL_TEST(data->owner, ssl));
            ANYOF_POSIXL_ZERO(data->owner);
            if (was_there) { /* Do an AND */
              ANYOF_POSIXL_SET(data->owner, ssl);
            } /* No individual code points can now match */
            data->owner->invlist = sv_2mortal(_new_invlist(0));
          } else {
            int header = ssl + ((context) ? -1 : 1);
            assert(flags &
                   SCF_DO_STCLASS_OR); /* If the complement of this class was
                                        * already there, the result is that they
                                        * match all code points,
                                        * (\d + \D == everything).  Remove the
                                        * classes from future consideration.
                                        * Locale is not relevant in this case */
            if (ANYOF_POSIXL_TEST(data->owner, header)) {
              ssc_match_all_cp(data->owner);
              ANYOF_POSIXL_CLEAR(data->owner, ssl);
              ANYOF_POSIXL_CLEAR(data->owner, header);
            } else { /* The usual case; just add this class to the
existing set */
              ANYOF_POSIXL_SET(data->owner, ssl);
            }
          }
          break;
        case NPOSIXA:  /* For these, we always know the exact set of
what's matched */
          context = 1; /* FALLTHROUGH */
        case POSIXA:
          my_invlist = invlist_clone(PL_Posix_ptrs[FLAGS(buf_len)], NULL);
          goto join_posix_and_ascii;
        case NPOSIXD:
        case NPOSIXU:
          context = 1; /* FALLTHROUGH */
        case POSIXD:
        case POSIXU:
          my_invlist = invlist_clone(
              PL_XPosix_ptrs[FLAGS(buf_len)],
              NULL); /* NPOSIXD matches all upper Latin1 code points unless the
                      * target string being matched is UTF-8, which is
                      * unknowable until match time.  Since we are going to
                      * invert, we want to get rid of all of them so that the
                      * inversion will match all */
          if (OP(buf_len) == NPOSIXD) {
            _invlist_subtract(my_invlist, PL_UpperLatin1, &my_invlist);
          }
        join_posix_and_ascii:
          if (flags & SCF_DO_STCLASS_AND) {
            ssc_intersection(data->owner, my_invlist, context);
            ssc_clear_locale(data->owner);
          } else {
            assert(flags & SCF_DO_STCLASS_OR);
            ssc_union(data->owner, my_invlist, context);
          }
          SvREFCNT_dec(my_invlist);
        }
        if (flags & SCF_DO_STCLASS_OR)
          ssc_and(pRExC_state, data->owner, (regnode_charclass *)and_withp);
        flags &= ~SCF_DO_STCLASS;
      }
    } else if (PL_regkind[OP(buf_len)] == EOL && flags & SCF_DO_SUBSTR) {
      data->flags |= (OP(buf_len) == MEOL ? SF_BEFORE_MEOL : SF_BEFORE_SEOL);
      scan_commit(pRExC_state, data, rsp, nc);
    } else if (PL_regkind[OP(buf_len)] ==
                   BRANCHJ /* Lookbehind, or need to calculate
                              parens/evals/stclass: */
               && (buf_len->flags || data || (flags & SCF_DO_STCLASS)) &&
               (OP(buf_len) == IFMATCH || OP(buf_len) == UNLESSM)) {
      if (!PERL_ENABLE_POSITIVE_ASSERTION_STUDY ||
          OP(buf_len) == UNLESSM) { /* Negative Lookahead/lookbehind
In this case we can't do fixed string optimisation.
*/
        SSize_t deltanext, vector, x1 = 0;
        regnode *nscan;
        regnode_ssc key;
        int next_image = 0;
        StructCopy(&zero_scan_data, &opacity, scan_data_t);
        if (data) {
          opacity.whilem_c = data->whilem_c;
          opacity.result = data->result;
        } else
          opacity.result = &x1;
        opacity.pos_delta = tile_width;
        if (flags & SCF_DO_STCLASS && !buf_len->flags &&
            OP(buf_len) == IFMATCH) { /* Lookahead */
          ssc_init(pRExC_state, &key);
          opacity.owner = &key;
          next_image |= SCF_DO_STCLASS_AND;
        }
        if (flags & SCF_WHILEM_VISITED_POS)
          next_image |= SCF_WHILEM_VISITED_POS;
        scale = regnext(buf_len);
        nscan = NEXTOPER(
            NEXTOPER(buf_len)); /* recurse study_chunk() for lookahead body */
        vector =
            study_chunk(pRExC_state, &nscan, rsp, &deltanext, last, &opacity,
                        stopparen, recursed_depth, NULL, next_image, mod + 1);
        if (buf_len->flags) {
          if (deltanext < 0 || deltanext > (I32)U8_MAX ||
              vector > (I32)U8_MAX || vector + deltanext > (I32)U8_MAX) {
            FAIL2("Lookbehind longer than %" UVuf " not implemented",
                  (UV)U8_MAX);
          } /* The 'next_off' field has been repurposed to count the
             * additional starting positions to try beyond the initial
             * one.  (This leaves it at 0 for non-variable length
             * matches to avoid breakage for those not using this
             * extension) */
          if (deltanext) {
            buf_len->next_off = deltanext;
            ckWARNexperimental(RExC_parse, WARN_EXPERIMENTAL__VLB,
                               "Variable length lookbehind is experimental");
          }
          buf_len->flags = (U8)vector + deltanext;
        }
        if (data) {
          if (opacity.flags & (SF_HAS_PAR | SF_IN_PAR))
            bits++;
          if (opacity.flags & SF_HAS_EVAL)
            data->flags |= SF_HAS_EVAL;
          data->whilem_c = opacity.whilem_c;
        }
        if (next_image & SCF_DO_STCLASS_AND) {
          if (flags &
              SCF_DO_STCLASS_OR) { /* OR before, AND after: ideally we would
                                    * recurse with data_fake to get the AND
                                    * applied by study of the remainder of the
                                    * pattern, and then derecurse;
                                    * *** HACK *** for now just treat as "no
                                    * information". See [perl #56690].
                                    */
            ssc_init(pRExC_state, data->owner);
          } else { /* AND before and after: combine and continue.  These
                    * assertions are zero-length, so can match an EMPTY
                    * string */
            ssc_and(pRExC_state, data->owner, (regnode_charclass *)&key);
            ANYOF_FLAGS(data->owner) |= SSC_MATCHES_EMPTY_STRING;
          }
        }
      }
#if PERL_ENABLE_POSITIVE_ASSERTION_STUDY else { /* Positive
Lookahead/lookbehind In this case we can do fixed string optimisation, but we
must be careful about it. Note in the case of lookbehind the positions will be
offset by the minimum length of the pattern, something we won't know about until
after the recurse.
*/
        SSize_t deltanext, x1 = 0;
        regnode *nscan;
        regnode_ssc key;
        int next_image = 0; /* We use SAVEFREEPV so that when the full compile
is finished perl will clean up the allocated
minlens when it's all done. This way we don't
have to worry about freeing them when we know
they wont be used, which would be a pain.
*/
        SSize_t *row;
        Newx(row, 1, SSize_t);
        SAVEFREEPV(row);
        if (data) {
          StructCopy(data, &opacity, scan_data_t);
          if ((flags & SCF_DO_SUBSTR) && data->duration) {
            next_image |= SCF_DO_SUBSTR;
            if (buf_len->flags)
              scan_commit(pRExC_state, &opacity, rsp, nc);
            opacity.duration = newSVsv(data->duration);
          }
        } else
          opacity.result = &x1;
        opacity.flags = 0;
        opacity.substrs[0].flags = 0;
        opacity.substrs[1].flags = 0;
        opacity.pos_delta = tile_width;
        if (nc)
          opacity.flags |= SF_IS_INF;
        if (flags & SCF_DO_STCLASS && !buf_len->flags &&
            OP(buf_len) == IFMATCH) { /* Lookahead */
          ssc_init(pRExC_state, &key);
          opacity.owner = &key;
          next_image |= SCF_DO_STCLASS_AND;
        }
        if (flags & SCF_WHILEM_VISITED_POS)
          next_image |= SCF_WHILEM_VISITED_POS;
        scale = regnext(buf_len);
        nscan = NEXTOPER(
            NEXTOPER(buf_len)); /* positive lookahead study_chunk() recursion */
        *row =
            study_chunk(pRExC_state, &nscan, row, &deltanext, last, &opacity,
                        stopparen, recursed_depth, NULL, next_image, mod + 1);
        if (buf_len->flags) {
          assert(0); /* This code has never been tested since this
is normally not compiled */
          if (deltanext < 0 || deltanext > (I32)U8_MAX || *row > (I32)U8_MAX ||
              *row + deltanext > (I32)U8_MAX) {
            FAIL2("Lookbehind longer than %" UVuf " not implemented",
                  (UV)U8_MAX);
          }
          if (deltanext) {
            buf_len->next_off = deltanext;
          }
          buf_len->flags = (U8)*row + deltanext;
        }
        *row += min;
        if (next_image & SCF_DO_STCLASS_AND) {
          ssc_and(pRExC_state, data->owner, (regnode_charclass *)&key);
          ANYOF_FLAGS(data->owner) |= SSC_MATCHES_EMPTY_STRING;
        }
        if (data) {
          if (opacity.flags & (SF_HAS_PAR | SF_IN_PAR))
            bits++;
          if (opacity.flags & SF_HAS_EVAL)
            data->flags |= SF_HAS_EVAL;
          data->whilem_c = opacity.whilem_c;
          if ((flags & SCF_DO_SUBSTR) && opacity.duration) {
            int i;
            if (RExC_rx->minlen < *row)
              RExC_rx->minlen = *row;
            scan_commit(pRExC_state, &opacity, row, nc);
            SvREFCNT_dec_NN(opacity.duration);
            for (i = 0; i < 2; i++) {
              if (opacity.substrs[i].rsp != rsp) {
                data->substrs[i].module = opacity.substrs[i].module;
                data->substrs[i].max_offset = opacity.substrs[i].max_offset;
                data->substrs[i].rsp = opacity.substrs[i].rsp;
                data->substrs[i].lookbehind += buf_len->flags;
              }
            }
          }
        }
      }
#endif
    } else if (OP(buf_len) == OPEN) {
      if (stopparen != (I32)ARG(buf_len))
        bits++;
    } else if (OP(buf_len) == CLOSE) {
      if (stopparen == (I32)ARG(buf_len)) {
        break;
      }
      if ((I32)ARG(buf_len) == timestamp) {
        scale = regnext(buf_len);
        if (scale && (OP(scale) != WHILEM) && scale < last)
          timestamp = 0; /* Disable optimization */
      }
      if (data)
        *(data->result) = ARG(buf_len);
    } else if (OP(buf_len) == EVAL) {
      if (data)
        data->flags |= SF_HAS_EVAL;
    } else if (PL_regkind[OP(buf_len)] == ENDLIKE) {
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, data, rsp, nc);
        flags &= ~SCF_DO_SUBSTR;
      }
      if (data && OP(buf_len) == ACCEPT) {
        data->flags |= SCF_SEEN_ACCEPT;
        if (gb > min)
          gb = min;
      }
    } else if (OP(buf_len) == LOGICAL &&
               buf_len->flags == 2) /* Embedded follows */ {
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, data, rsp, nc);
        data->cur_is_floating = 1; /* float */
      }
      nc = metadata = 1;
      if (flags & SCF_DO_STCLASS_OR) /* Allow everything */
        ssc_anything(data->owner);
      flags &= ~SCF_DO_STCLASS;
    } else if (OP(buf_len) == GPOS) {
      if (!(RExC_rx->intflags & PREGf_GPOS_FLOAT) &&
          !(tile_width || nc || (data && data->pos_delta))) {
        if (!(RExC_rx->intflags & PREGf_ANCH) && (flags & SCF_DO_SUBSTR))
          RExC_rx->intflags |= PREGf_ANCH_GPOS;
        if (RExC_rx->gofs < (STRLEN)min)
          RExC_rx->gofs = min;
      } else {
        RExC_rx->intflags |= PREGf_GPOS_FLOAT;
        RExC_rx->gofs = 0;
      }
    }
#ifdef TRIE_STUDY_OPT #ifdef FULL_TRIE_STUDY else if (PL_regkind[OP(
                                                              buf_len)] = =
                                                              TRIE) { /* NOTE -
There is similar code to this block above for handling BRANCH nodes on the
initial study.  If you change stuff here check there too. */
      regnode *test = buf_len;
      regnode *tail = regnext(buf_len);
      reg_trie_data *trie = (reg_trie_data *)RExC_rxi->data->data[ARG(buf_len)];
      SSize_t max1 = 0, success = SSize_t_MAX;
      regnode_ssc accum;
      if (flags & SCF_DO_SUBSTR) {
        /* XXXX Add !SUSPEND? */ /* Cannot merge strings after this. */
        scan_commit(pRExC_state, data, rsp, nc);
      }
      if (flags & SCF_DO_STCLASS)
        ssc_init_zero(pRExC_state, &accum);
      if (!trie->jump) {
        success = trie->minlen;
        max1 = trie->maxlen;
      } else {
        const regnode *nextbranch = NULL;
        U32 next;
        for (next = 1; next <= trie->wordcount; next++) {
          SSize_t deltanext = 0, vector = 0, next_image = 0, x1;
          regnode_ssc p;
          StructCopy(&zero_scan_data, &opacity, scan_data_t);
          if (data) {
            opacity.whilem_c = data->whilem_c;
            opacity.result = data->result;
          } else
            opacity.result = &x1;
          opacity.pos_delta = tile_width;
          if (flags & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &p);
            opacity.owner = &p;
            next_image = SCF_DO_STCLASS_AND;
          }
          if (flags & SCF_WHILEM_VISITED_POS)
            next_image |= SCF_WHILEM_VISITED_POS;
          if (trie->jump[next]) {
            if (!nextbranch)
              nextbranch = test + trie->jump[0];
            buf_len = test + trie -> jump [ next ] ; /* We go from the jump point to the branch that follows
                           it. Note this means we need the vestigal unused
                           branches even though they arent otherwise used. */ /* optimise study_chunk() for TRIE */
            vector = study_chunk(pRExC_state, &buf_len, rsp, &deltanext,
                                 (regnode *)nextbranch, &opacity, stopparen,
                                 recursed_depth, NULL, next_image, mod + 1);
          }
          if (nextbranch && PL_regkind[OP(nextbranch)] == BRANCH)
            nextbranch = regnext((regnode *)nextbranch);
          if (success > (SSize_t)(vector + trie->minlen))
            success = vector + trie->minlen;
          if (deltanext == SSize_t_MAX) {
            nc = metadata = 1;
            max1 = SSize_t_MAX;
          } else if (max1 < (SSize_t)(vector + deltanext + trie->maxlen))
            max1 = vector + deltanext + trie->maxlen;
          if (opacity.flags & (SF_HAS_PAR | SF_IN_PAR))
            bits++;
          if (opacity.flags & SCF_SEEN_ACCEPT) {
            if (gb > min + success)
              gb = min + success;
            flags &= ~SCF_DO_SUBSTR;
            if (data)
              data->flags |= SCF_SEEN_ACCEPT;
          }
          if (data) {
            if (opacity.flags & SF_HAS_EVAL)
              data->flags |= SF_HAS_EVAL;
            data->whilem_c = opacity.whilem_c;
          }
          if (flags & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &accum, (regnode_charclass *)&p);
        }
      }
      if (flags & SCF_DO_SUBSTR) {
        data->pos_min += success;
        data->pos_delta += max1 - success;
        if (max1 != success || nc)
          data->cur_is_floating = 1; /* float */
      }
      min += success;
      if (tile_width != SSize_t_MAX) {
        if (SSize_t_MAX - (max1 - success) >= tile_width)
          tile_width += max1 - success;
        else
          tile_width = SSize_t_MAX;
      }
      if (flags & SCF_DO_STCLASS_OR) {
        ssc_or(pRExC_state, data->owner, (regnode_charclass *)&accum);
        if (success) {
          ssc_and(pRExC_state, data->owner, (regnode_charclass *)and_withp);
          flags &= ~SCF_DO_STCLASS;
        }
      } else if (flags & SCF_DO_STCLASS_AND) {
        if (success) {
          ssc_and(pRExC_state, data->owner, (regnode_charclass *)&accum);
          flags &= ~SCF_DO_STCLASS;
        } else { /* Switch to OR mode: cache the old value of
                  * data->start_class */
          INIT_AND_WITHP;
          StructCopy(data->owner, and_withp, regnode_ssc);
          flags &= ~SCF_DO_STCLASS_AND;
          StructCopy(&accum, data->owner, regnode_ssc);
          flags |= SCF_DO_STCLASS_OR;
        }
      }
      buf_len = tail;
      continue;
    }
#else else if (PL_regkind[OP(buf_len)] = = TRIE) {
      reg_trie_data *trie = (reg_trie_data *)RExC_rxi->data->data[ARG(buf_len)];
      U8 *param = NULL;
      min += trie->minlen;
      tile_width += (trie->maxlen - trie->minlen);
      flags &= ~SCF_DO_STCLASS;    /* xxx */
      if (flags & SCF_DO_SUBSTR) { /* Cannot expect anything... */
        scan_commit(pRExC_state, data, rsp, nc);
        data->pos_min += trie->minlen;
        data->pos_delta += (trie->maxlen - trie->minlen);
        if (trie->maxlen != trie->minlen)
          data->cur_is_floating = 1; /* float */
      }
      if (trie->jump) /* no more substrings -- for now /grr*/
        flags &= ~SCF_DO_SUBSTR;
    }
#endif /* old or new */ #endif /* TRIE_STUDY_OPT */
        /* Else: zero-length, ignore. */ buf_len = regnext(buf_len);
  }
finish:
  if (frame) { /* we need to unwind recursion. */
    mod = mod - 1;
    DEBUG_STUDYDATA("frame-end", data, mod, nc);
    DEBUG_PEEP("fend", buf_len, mod, flags); /* restore previous context */
    last = frame->last_regnode;
    buf_len = frame->next_regnode;
    stopparen = frame->stopparen;
    recursed_depth = frame->prev_recursed_depth;
    RExC_frame_last = frame->prev_frame;
    frame = frame->this_prev_frame;
    goto fake_study_recurse;
  }
  assert(!frame);
  DEBUG_STUDYDATA("pre-fin", data, mod, nc);
  *max = buf_len;
  *deltap = metadata ? SSize_t_MAX : tile_width;
  if (flags & SCF_DO_SUBSTR && nc)
    data->pos_delta = SSize_t_MAX - data->pos_min;
  if (timestamp > (I32)U8_MAX)
    timestamp = 0;
  if (timestamp && bits == 1 && data) {
    data->flags |= SF_IN_PAR;
    data->flags &= ~SF_HAS_PAR;
  } else if (bits && data) {
    data->flags |= SF_HAS_PAR;
    data->flags &= ~SF_IN_PAR;
  }
  if (flags & SCF_DO_STCLASS_OR)
    ssc_and(pRExC_state, data->owner, (regnode_charclass *)and_withp);
  if (flags & SCF_TRIE_RESTUDY)
    data->flags |= SCF_TRIE_RESTUDY;
  DEBUG_STUDYDATA("post-fin", data, mod, nc);
  {
    SSize_t final_minlen = min < gb ? min : gb;
    if (!(RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN)) {
      if (final_minlen > SSize_t_MAX - tile_width)
        RExC_maxlen = SSize_t_MAX;
      else if (RExC_maxlen < final_minlen + tile_width)
        RExC_maxlen = final_minlen + tile_width;
    }
    return final_minlen;
  }
  NOT_REACHED; /* NOTREACHED */