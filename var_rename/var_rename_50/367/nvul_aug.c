STATIC SSize_t S_study_chunk(
    pTHX_ RExC_state_t *pRExC_state, regnode **scanp, SSize_t *minlenp,
    SSize_t *magick_restrict, regnode *sections, scan_data_t *data,
    I32 stopparen, U32 clone_info, regnode_ssc *a, U32 flags,
    U32 user_nodemask) /* scanp: Start here (read-write). */ /* deltap: Write
                                                                maxlen-minlen
                                                                here. */
/* last: Stop before this one. */     /* data: string data about the pattern */
/* stopparen: treat close N as END */ /* recursed: which subroutines have we
                                         recursed into */
/* and_withp: Valid if flags & SCF_DO_STCLASS_OR */ {
  dVAR; /* There must be at least this number of characters to match */
  SSize_t string = 0;
  I32 pars = 0, code;
  regnode *scan = *scanp, *next;
  SSize_t dest = 0;
  int nc = (flags & SCF_DO_SUBSTR) && (data->flags & SF_IS_INF);
  int bytes_per_pixel = 0; /* The studied chunk is infinite */
  I32 is_par = OP(scan) == OPEN ? ARG(scan) : 0;
  scan_data_t ss;
  SV *str = NULL;
  regnode *first_non_open = scan;
  SSize_t self = SSize_t_MAX;
  scan_frame *ms = NULL;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_STUDY_CHUNK;
  RExC_study_started = 1;
  Zero(&ss, 1, scan_data_t);
  if (user_nodemask == 0) {
    while (first_non_open && OP(first_non_open) == OPEN)
      first_non_open = regnext(first_non_open);
  }
fake_study_recurse:
  DEBUG_r(RExC_study_chunk_recursed_count++;);
  DEBUG_OPTIMISE_MORE_r({
    Perl_re_indentf(aTHX_ "study_chunk stopparen=%ld recursed_count=%lu "
                          "depth=%lu recursed_depth=%lu scan=%p last=%p",
                    user_nodemask, (long)stopparen,
                    (unsigned long)RExC_study_chunk_recursed_count,
                    (unsigned long)user_nodemask, (unsigned long)clone_info,
                    scan, sections);
    if (clone_info) {
      U32 i;
      U32 j;
      for (j = 0; j < clone_info; j++) {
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
        if (j + 1 < clone_info) {
          Perl_re_printf(aTHX_ ",");
        }
      }
    }
    Perl_re_printf(aTHX_ "\n");
  });
  while (scan && OP(scan) != END && scan < sections) {
    UV min_subtract = 0;  /* How mmany chars to subtract from the minimum
node length to get a real minimum (because
the folded version may be shorter) */
    bool prchind = FALSE; /* Peephole optimizer: */
    DEBUG_STUDYDATA("Peep", data, user_nodemask, nc);
    DEBUG_PEEP("Peep", scan, user_nodemask,
               flags); /* The reason we do this here is that we need to deal
                        * with things like
                        * /(?:f)(?:o)(?:o)/ which cant be dealt with by the
                        * normal EXACT parsing code, as each (?:..) is handled
                        * by a different invocation of reg() -- Yves
                        */
    JOIN_EXACT(scan, &min_subtract, &prchind, 0); /* Follow the next-chain of
the current node and optimize away all the NOTHINGs from it.  */
    if (OP(scan) != CURLYX) {
      const int max =
          (sdb[OP(scan)] ? I32_MAX /* I32 may be smaller than U16 on CRAYs! */
                         : (I32_MAX < U16_MAX ? I32_MAX : U16_MAX));
      int obj = (sdb[OP(scan)] ? ARG(scan) : NEXT_OFF(scan));
      int regs;
      regnode *n = scan; /* Skip NOTHING and LONGJMP. */
      while ((n = regnext(n)) &&
             ((PL_regkind[OP(n)] == NOTHING && (regs = NEXT_OFF(n))) ||
              ((OP(n) == LONGJMP) && (regs = ARG(n)))) &&
             obj + regs < max)
        obj += regs;
      if (sdb[OP(scan)])
        ARG(scan) = obj;
      else
        NEXT_OFF(scan) = obj;
    } /* The principal pseudo-switch.  Cannot be a switch, since we
look into several different things.  */
    if (OP(scan) == DEFINEP) {
      SSize_t minlen = 0;
      SSize_t field = 0;
      SSize_t fake_last_close = 0;
      I32 f = SCF_IN_DEFINE;
      StructCopy(&zero_scan_data, &ss, scan_data_t);
      scan = regnext(scan);
      assert(OP(scan) == IFTHEN);
      DEBUG_PEEP("expect IFTHEN", scan, user_nodemask, flags);
      ss.last_closep = &fake_last_close;
      minlen = *minlenp;
      next = regnext(scan);
      scan = NEXTOPER(NEXTOPER(scan));
      DEBUG_PEEP("scan", scan, user_nodemask, flags);
      DEBUG_PEEP ( "next" , next , user_nodemask , flags ) ; /* we suppose the run is continuous, last=next...
             * NOTE we dont use the return here! */ /* DEFINEP study_chunk() recursion */
      (void)study_chunk(pRExC_state, &scan, &minlen, &field, next, &ss,
                        stopparen, clone_info, NULL, f, user_nodemask + 1);
      scan = next;
    } else if (OP(scan) == BRANCH || OP(scan) == BRANCHJ ||
               OP(scan) == IFTHEN) {
      next = regnext(scan);
      code = OP(scan); /* The op(next)==code check below is to see if we
                        * have "BRANCH-BRANCH", "BRANCHJ-BRANCHJ",
                        * "IFTHEN-IFTHEN" IFTHEN is special as it might not
                        * appear in pairs. Not sure whether BRANCH-BRANCHJ is
                        * possible, regardless we dont handle it cleanly. */
      if (OP(next) == code ||
          code == IFTHEN) { /* NOTE - There is similar code to this block below
                             * for handling TRIE nodes on a re-study.  If you
                             * change stuff here check there too. */
        SSize_t version_number = 0, nibble = SSize_t_MAX, base = 0;
        regnode_ssc depth;
        regnode *const startbranch = scan;
        if (flags & SCF_DO_SUBSTR) { /* Cannot merge strings after this. */
          scan_commit(pRExC_state, data, minlenp, nc);
        }
        if (flags & SCF_DO_STCLASS)
          ssc_init_zero(pRExC_state, &depth);
        while (OP(scan) == code) {
          SSize_t field, module, palette;
          I32 f = 0;
          regnode_ssc this_class;
          DEBUG_PEEP("Branch", scan, user_nodemask, flags);
          base++;
          StructCopy(&zero_scan_data, &ss, scan_data_t);
          if (data) {
            ss.length = data->length;
            ss.last_closep = data->last_closep;
          } else
            ss.last_closep = &palette;
          ss.pos_delta = dest;
          next = regnext(scan);
          scan = NEXTOPER(scan); /* everything */
          if (code != BRANCH)    /* everything but BRANCH */
            scan = NEXTOPER(scan);
          if (flags & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &this_class);
            ss.start_class = &this_class;
            f = SCF_DO_STCLASS_AND;
          }
          if (flags & SCF_WHILEM_VISITED_POS)
            f |= SCF_WHILEM_VISITED_POS;
                /* we suppose the run is continuous, last=next...*/ /* recurse
                                                                       study_chunk()
                                                                       for each
                                                                       BRANCH in
                                                                       an
                                                                       alternation
                                                                     */
          module =
              study_chunk(pRExC_state, &scan, minlenp, &field, next, &ss,
                          stopparen, clone_info, NULL, f, user_nodemask + 1);
          if (nibble > module)
            nibble = module;
          if (field == SSize_t_MAX) {
            nc = bytes_per_pixel = 1;
            version_number = SSize_t_MAX;
          } else if (version_number < module + field)
            version_number = module + field;
          scan = next;
          if (ss.flags & (SF_HAS_PAR | SF_IN_PAR))
            pars++;
          if (ss.flags & SCF_SEEN_ACCEPT) {
            if (self > module)
              self = string + nibble;
            flags &= ~SCF_DO_SUBSTR;
            if (data)
              data->flags |= SCF_SEEN_ACCEPT;
          }
          if (data) {
            if (ss.flags & SF_HAS_EVAL)
              data->flags |= SF_HAS_EVAL;
            data->length = ss.length;
          }
          if (flags & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &depth, (regnode_charclass *)&this_class);
        }
        if (code == IFTHEN && base < 2) /* Empty ELSE branch */
          nibble = 0;
        if (flags & SCF_DO_SUBSTR) {
          data->pos_min += nibble;
          if (data->pos_delta >= SSize_t_MAX - (version_number - nibble))
            data->pos_delta = SSize_t_MAX;
          else
            data->pos_delta += version_number - nibble;
          if (version_number != nibble || nc)
            data->cur_is_floating = 1;
        }
        string += nibble;
        if (dest == SSize_t_MAX ||
            SSize_t_MAX - dest - (version_number - nibble) < 0)
          dest = SSize_t_MAX;
        else
          dest += version_number - nibble;
        if (flags & SCF_DO_STCLASS_OR) {
          ssc_or(pRExC_state, data->start_class, (regnode_charclass *)&depth);
          if (nibble) {
            ssc_and(pRExC_state, data->start_class, (regnode_charclass *)a);
            flags &= ~SCF_DO_STCLASS;
          }
        } else if (flags & SCF_DO_STCLASS_AND) {
          if (nibble) {
            ssc_and(pRExC_state, data->start_class,
                    (regnode_charclass *)&depth);
            flags &= ~SCF_DO_STCLASS;
          } else { /* Switch to OR mode: cache the old value of
                    * data->start_class */
            INIT_AND_WITHP;
            StructCopy(data->start_class, a, regnode_ssc);
            flags &= ~SCF_DO_STCLASS_AND;
            StructCopy(&depth, data->start_class, regnode_ssc);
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
          int made = 0;
          if (!str) {
            str = get_sv(RE_TRIE_MAXBUF_NAME, 1);
            if (!SvIOK(str))
              sv_setiv(str, RE_TRIE_MAXBUF_INIT);
          }
          if (SvIV(str) >= 0) {
            regnode *override;
            regnode *first = (regnode *)NULL;
            regnode *sections = (regnode *)NULL;
            regnode *tail = scan;
            U8 passwd = 0;
            U32 arg = 0; /* var tail is used because there may be a TAIL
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
              Perl_re_indentf(aTHX_ "%s %" UVuf ":%s\n", user_nodemask + 1,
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
                for (override = startbranch; override != scan;
                     override = regnext(override)) {
              regnode *const minlen = NEXTOPER(override);
              U8 noper_type = OP(minlen);
              U8 option = TRIE_TYPE(noper_type);
#if defined(DEBUGGING) ||
                  defined(NOJUMPTRIE)
                      regnode *const noper_next = regnext(minlen);
              U8 noper_next_type =
                  (noper_next && noper_next < tail) ? OP(noper_next) : 0;
              U8 sdb_parent = (noper_next && noper_next < tail)
                                  ? TRIE_TYPE(noper_next_type)
                                  : 0;
#endif DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, override, NULL, pRExC_state);
                Perl_re_indentf(aTHX_ "- %d:%s (%d)", user_nodemask + 1,
                                REG_NODE_NUM(override),
                                SvPV_nolen_const(RExC_mysv),
                                REG_NODE_NUM(override));
                regprop(RExC_rx, RExC_mysv, minlen, NULL, pRExC_state);
                Perl_re_printf(aTHX_ " -> %d:%s", REG_NODE_NUM(minlen),
                               SvPV_nolen_const(RExC_mysv));
                if (noper_next) {
                  regprop(RExC_rx, RExC_mysv, noper_next, NULL, pRExC_state);
                  Perl_re_printf(aTHX_ "\t=> %d:%s\t", REG_NODE_NUM(noper_next),
                                 SvPV_nolen_const(RExC_mysv));
                }
                Perl_re_printf(
                    aTHX_
                    "(First==%d,Last==%d,Cur==%d,tt==%s,ntt==%s,nntt==%s)\n",
                    REG_NODE_NUM(first), REG_NODE_NUM(sections),
                    REG_NODE_NUM(override), PL_reg_name[passwd],
                    PL_reg_name[option], PL_reg_name[sdb_parent]);
              }); /* Is noper a trieable nodetype that can be merged
                   * with the current trie (if there is one)? */
              if (option &&
                  ((option == NOTHING) || (passwd == NOTHING) ||
                   (passwd == option)) #ifdef NOJUMPTRIE &&
                  noper_next >= tail #endif &&
                  arg < U16_MAX) { /* Handle mergable triable node Either we are
                                    * the first node in a new trieable sequence,
                                    * in which case we do some bookkeeping,
                                    * otherwise we update the end pointer. */
                if (!first) {
                  first = override;
                  if (option == NOTHING) {
#if !defined(DEBUGGING) && !defined(NOJUMPTRIE)
                                                   regnode *const noper_next =
                        regnext(minlen);
                    U8 noper_next_type =
                        (noper_next && noper_next < tail) ? OP(noper_next) : 0;
                    U8 sdb_parent =
                        noper_next_type ? TRIE_TYPE(noper_next_type) : 0;
#endif if (sdb_parent) { passwd = sdb_parent; }
                    else if (noper_next_type) { /* a NOTHING regop is 1 regop
                                                 * wide. We need at least two
                                                 * for a trie so we can't merge
                                                 * this in */
                      first = NULL;
                    }
                  } else {
                    passwd = option;
                  }
                } else {
                  if (passwd == NOTHING)
                    passwd = option;
                  sections = override;
                }
                if (first)
                  arg++;
              }                 /* end handle mergable triable node */
              else {            /* handle unmergable node -
                                 * noper may either be a triable node which can
                                 * not be tried together with the current trie,
                                 * or a non triable node */
                if (sections) { /* If last is set and trietype is not
                                 * NOTHING then we have found at least two
                                 * triable branch sequences in a row of a
                                 * similar trietype so we can turn them
                                 * into a trie. If/when we allow NOTHING to
                                 * start a trie sequence this condition
                                 * will be required, and it isn't expensive
                                 * so we leave it in for now. */
                  if (passwd && passwd != NOTHING)
                    make_trie(pRExC_state, startbranch, first, override, tail,
                              arg, passwd, user_nodemask + 1);
                  sections = NULL; /* note: we clear/update
first, trietype etc below,
so we dont do it here */
                }
                if (option #ifdef NOJUMPTRIE &&
                    noper_next >= tail #endif) { /* noper is triable, so we can
                                                  * start a new trie sequence */
                  arg = 1;
                  first = override;
                  passwd = option;
                } else if (first) { /* if we already saw a first but the
                                     * current node is not triable then we have
                                     * to reset the first information. */
                  arg = 0;
                  first = NULL;
                  passwd = 0;
                }
              } /* end handle unmergable node */
            }   /* loop over branches */
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, override, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "- %s (%d) <SCAN FINISHED> ",
                              user_nodemask + 1, SvPV_nolen_const(RExC_mysv),
                              REG_NODE_NUM(override));
              Perl_re_printf(aTHX_ "(First==%d, Last==%d, Cur==%d, tt==%s)\n",
                             REG_NODE_NUM(first), REG_NODE_NUM(sections),
                             REG_NODE_NUM(override), PL_reg_name[passwd]);
            });
            if (sections && passwd) {
              if (passwd !=
                  NOTHING) { /* the last branch of the sequence was part of
                              * a trie, so we have to construct it here
                              * outside of the loop */
                made = make_trie(pRExC_state, startbranch, first, scan, tail,
                                 arg, passwd, user_nodemask + 1);
#ifdef TRIE_STUDY_OPT if (((made == MADE_EXACT_TRIE &&
                                            startbranch == first) ||
                                           (first_non_open == first)) &&
                                          user_nodemask == 0) {
                  flags |= SCF_TRIE_RESTUDY;
                  if (startbranch == first && scan >= tail) {
                    RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
                  }
                }
#endif
              } else { /* at this point we know whatever we have is a
                        * NOTHING sequence/branch AND if 'startbranch'
                        * is 'first' then we can turn the whole thing
                        * into a NOTHING
                        */
                if (startbranch == first) {
                  regnode *opt; /* the entire thing is a NOTHING sequence,
                                 * something like this: (?:|) So we can
                                 * turn it into a plain NOTHING op. */
                  DEBUG_TRIE_COMPILE_r({
                    regprop(RExC_rx, RExC_mysv, override, NULL, pRExC_state);
                    Perl_re_indentf(
                        aTHX_ "- %s (%d) <NOTHING BRANCH SEQUENCE>\n",
                        user_nodemask + 1, SvPV_nolen_const(RExC_mysv),
                        REG_NODE_NUM(override));
                  });
                  OP(startbranch) = NOTHING;
                  NEXT_OFF(startbranch) = tail - startbranch;
                  for (opt = startbranch + 1; opt < tail; opt++)
                    OP(opt) = OPTIMIZED;
                }
              }
            }                       /* end if ( last) */
          }                         /* TRIE_MAXBUF is non zero */
        }                           /* do trie */
      } else if (code == BRANCHJ) { /* single branch is optimized. */
        scan = NEXTOPER(NEXTOPER(scan));
      } else /* single branch is optimized. */
        scan = NEXTOPER(scan);
      continue;
    } else if (OP(scan) == SUSPEND || OP(scan) == GOSUB) {
      I32 paren = 0;
      regnode *output = NULL;
      regnode *end = NULL;
      U32 pb = clone_info;
      if (OP(scan) !=
          SUSPEND) { /* GOSUB */ /* Do setup, note this code has side effects
                                  * beyond the rest of this block. Specifically
                                  * setting RExC_recurse[] must happen at least
                                  * once during study_chunk(). */
        paren = ARG(scan);
        RExC_recurse[ARG2L(scan)] = scan;
        output = REGNODE_p(RExC_open_parens[paren]);
        end =
            REGNODE_p(RExC_close_parens[paren]); /* NOTE we MUST always execute
                                                  * the above code, even if we
                                                  * do nothing with a GOSUB */
        if ((flags & SCF_IN_DEFINE) ||
            ((bytes_per_pixel || nc || (data && data->flags & SF_IS_INF)) &&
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
          scan = regnext(scan);
          continue;
        }
        if (!clone_info ||
            !PAREN_TEST(
                RExC_study_chunk_recursed +
                    ((clone_info - 1) * RExC_study_chunk_recursed_bytes),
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
          if (!clone_info) {
            Zero(RExC_study_chunk_recursed, RExC_study_chunk_recursed_bytes,
                 U8);
          } else {
            Copy(RExC_study_chunk_recursed +
                     ((clone_info - 1) * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed +
                     (clone_info * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed_bytes, U8);
          } /* we havent recursed into this paren yet, so recurse into it */
          DEBUG_STUDYDATA("gosub-set", data, user_nodemask, nc);
          PAREN_SET(RExC_study_chunk_recursed +
                        (clone_info * RExC_study_chunk_recursed_bytes),
                    paren);
          pb = clone_info + 1;
        } else {
          DEBUG_STUDYDATA(
              "gosub-inf", data, user_nodemask,
              nc); /* some form of infinite recursion, assume infinite length
                    * */
          if (flags & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, data, minlenp, nc);
            data->cur_is_floating = 1;
          }
          nc = bytes_per_pixel = 1;
          if (flags & SCF_DO_STCLASS_OR) /* Allow everything */
            ssc_anything(data->start_class);
          flags &= ~SCF_DO_STCLASS;
          output = NULL; /* reset start so we dont recurse later on. */
        }
      } else {
        paren = stopparen;
        output = scan + 2;
        end = regnext(scan);
      }
      if (output) {
        scan_frame *newframe;
        assert(end);
        if (!RExC_frame_last) {
          Newxz(newframe, 1, scan_frame);
          SAVEDESTRUCTOR_X(S_unwind_scan_frames, newframe);
          RExC_frame_head = newframe;
          RExC_frame_count++;
        } else if (!RExC_frame_last->next_frame) {
          Newxz(newframe, 1, scan_frame);
          RExC_frame_last->next_frame = newframe;
          newframe->prev_frame = RExC_frame_last;
          RExC_frame_count++;
        } else {
          newframe = RExC_frame_last->next_frame;
        }
        RExC_frame_last = newframe;
        newframe->next_regnode = regnext(scan);
        newframe->last_regnode = sections;
        newframe->stopparen = stopparen;
        newframe->prev_recursed_depth = clone_info;
        newframe->this_prev_frame = ms;
        DEBUG_STUDYDATA("frame-new", data, user_nodemask, nc);
        DEBUG_PEEP("fnew", scan, user_nodemask, flags);
        ms = newframe;
        scan = output;
        stopparen = paren;
        sections = end;
        user_nodemask = user_nodemask + 1;
        clone_info = pb;
        continue;
      }
    } else if (OP(scan) == EXACT || OP(scan) == EXACT_ONLY8 ||
               OP(scan) == EXACTL) {
      SSize_t l = STR_LEN(scan);
      UV uc;
      assert(l);
      if (UTF) {
        const U8 *const vstart = (U8 *)STRING(scan);
        uc = utf8_to_uvchr_buf(vstart, vstart + l, NULL);
        l = utf8_length(vstart, vstart + l);
      } else {
        uc = *((U8 *)STRING(scan));
      }
      string += l;
      if (flags &
          SCF_DO_SUBSTR) { /* Update longest substr. */ /* The code below
prefers earlier match for fixed offset, later match for variable offset.  */
        if (data->last_end == -1) { /* Update the start info. */
          data->last_start_min = data->pos_min;
          data->last_start_max =
              nc ? SSize_t_MAX : data->pos_min + data->pos_delta;
        }
        sv_catpvn(data->last_found, STRING(scan), STR_LEN(scan));
        if (UTF)
          SvUTF8_on(data->last_found);
        {
          SV *const sv = data->last_found;
          MAGIC *const xid =
              SvUTF8(sv) && SvMAGICAL(sv) ? mg_find(sv, PERL_MAGIC_utf8) : NULL;
          if (xid && xid->mg_len >= 0)
            xid->mg_len += utf8_length((U8 *)STRING(scan),
                                       (U8 *)STRING(scan) + STR_LEN(scan));
        }
        data->last_end = data->pos_min + l;
        data->pos_min += l; /* As in the first entry. */
        data->flags &= ~SF_BEFORE_EOL;
      } /* ANDing the code point leaves at most it, and not in locale, and
         * can't match null string */
      if (flags & SCF_DO_STCLASS_AND) {
        ssc_cp_and(data->start_class, uc);
        ANYOF_FLAGS(data->start_class) &= ~SSC_MATCHES_EMPTY_STRING;
        ssc_clear_locale(data->start_class);
      } else if (flags & SCF_DO_STCLASS_OR) {
        ssc_add_cp(data->start_class, uc);
        ssc_and(pRExC_state, data->start_class,
                (regnode_charclass *)
                    a); /* See commit msg
                           749e076fceedeb708a624933726e7989f2302f6a */
        ANYOF_FLAGS(data->start_class) &= ~SSC_MATCHES_EMPTY_STRING;
      }
      flags &= ~SCF_DO_STCLASS;
    } else if (PL_regkind[OP(scan)] ==
               EXACT) { /* But OP != EXACT!, so is EXACTFish */
      SSize_t l = STR_LEN(scan);
      const U8 *vstart = (U8 *)STRING(
          scan); /* Search for fixed substrings supports EXACT only. */
      if (flags & SCF_DO_SUBSTR) {
        assert(data);
        scan_commit(pRExC_state, data, minlenp, nc);
      }
      if (UTF) {
        l = utf8_length(vstart, vstart + l);
      }
      if (prchind) {
        RExC_seen |= REG_UNFOLDED_MULTI_SEEN;
      }
      string += l - min_subtract;
      assert(string >= 0);
      dest += min_subtract;
      if (flags & SCF_DO_SUBSTR) {
        data->pos_min += l - min_subtract;
        if (data->pos_min < 0) {
          data->pos_min = 0;
        }
        data->pos_delta += min_subtract;
        if (min_subtract) {
          data->cur_is_floating = 1; /* float */
        }
      }
      if (flags & SCF_DO_STCLASS) {
        SV *EXACTF_invlist = _make_exactf_invlist(pRExC_state, scan);
        assert(EXACTF_invlist);
        if (flags & SCF_DO_STCLASS_AND) {
          if (OP(scan) != EXACTFL)
            ssc_clear_locale(data->start_class);
          ANYOF_FLAGS(data->start_class) &= ~SSC_MATCHES_EMPTY_STRING;
          ANYOF_POSIXL_ZERO(data->start_class);
          ssc_intersection(data->start_class, EXACTF_invlist, FALSE);
        } else { /* SCF_DO_STCLASS_OR */
          ssc_union(data->start_class, EXACTF_invlist, FALSE);
          ssc_and(pRExC_state, data->start_class,
                  (regnode_charclass *)
                      a); /* See commit msg
                             749e076fceedeb708a624933726e7989f2302f6a */
          ANYOF_FLAGS(data->start_class) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        flags &= ~SCF_DO_STCLASS;
        SvREFCNT_dec(EXACTF_invlist);
      }
    } else if (REGNODE_VARIES(OP(scan))) {
      SSize_t bp, gb, module, field, result = 0;
      I32 ns = 0, f = flags;
      regnode *const stride = scan;
      regnode_ssc this_class;
      regnode_ssc *y0 = NULL;
      I32 next_is_eval = 0;
      switch (PL_regkind[OP(scan)]) {
      case WHILEM: /* End of (?:...)* . */
        scan = NEXTOPER(scan);
        goto finish;
      case PLUS:
        if (flags & (SCF_DO_SUBSTR | SCF_DO_STCLASS)) {
          next = NEXTOPER(scan);
          if (OP(next) == EXACT || OP(next) == EXACT_ONLY8 ||
              OP(next) == EXACTL || (flags & SCF_DO_STCLASS)) {
            bp = 1;
            gb = REG_INFTY;
            next = regnext(scan);
            scan = NEXTOPER(scan);
            goto do_curly;
          }
        }
        if (flags & SCF_DO_SUBSTR)
          data->pos_min++;
        string++; /* FALLTHROUGH */
      case STAR:
        next = NEXTOPER(
            scan); /* This temporary node can now be turned into EXACTFU, and
                    * must, as regexec.c doesn't handle it */
        if (OP(next) == EXACTFU_S_EDGE) {
          OP(next) = EXACTFU;
        }
        if (STR_LEN(next) == 1 && isALPHA_A(*STRING(next)) &&
            (OP(next) == EXACTFAA ||
             (OP(next) == EXACTFU &&
              !HAS_NONLATIN1_SIMPLE_FOLD_CLOSURE(
                  *STRING(next))))) { /* These differ in just one bit */
          U8 mask = ~('A' ^ 'a');
          assert(isALPHA_A(
              *STRING(next))); /* Then replace it by an ANYOFM node, with
                                * the mask set to the complement of the
                                * bit that differs between upper and lower
                                * case, and the lowest code point of the
                                * pair (which the '&' forces) */
          OP(next) = ANYOFM;
          ARG_SET(next, *STRING(next) & mask);
          FLAGS(next) = mask;
        }
        if (flags & SCF_DO_STCLASS) {
          bp = 0;
          gb = REG_INFTY;
          next = regnext(scan);
          scan = NEXTOPER(scan);
          goto do_curly;
        }
        if (flags & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, data, minlenp,
                      nc);           /* Cannot extend fixed substrings */
          data->cur_is_floating = 1; /* float */
        }
        nc = bytes_per_pixel = 1;
        scan = regnext(scan);
        goto optimize_curly_tail;
      case CURLY:
        if (stopparen > 0 && (OP(scan) == CURLYN || OP(scan) == CURLYM) &&
            (scan->flags == stopparen)) {
          bp = 1;
          gb = 1;
        } else {
          bp = ARG1(scan);
          gb = ARG2(scan);
        }
        next = regnext(scan);
        if (OP(scan) == CURLYX) {
          I32 lp = (data ? *(data->last_closep) : 0);
          scan->flags = ((lp <= (I32)U8_MAX) ? (U8)lp : U8_MAX);
        }
        scan = NEXTOPER(scan) + EXTRA_STEP_2ARGS;
        next_is_eval = (OP(scan) == EVAL);
      do_curly:
        if (flags & SCF_DO_SUBSTR) {
          if (bp == 0)
            scan_commit(pRExC_state, data, minlenp,
                        nc); /* Cannot extend fixed substrings */
          result = data->pos_min;
        }
        if (data) {
          ns = data->flags;
          data->flags &= ~(SF_HAS_PAR | SF_IN_PAR | SF_HAS_EVAL);
          if (nc)
            data->flags |= SF_IS_INF;
        }
        if (flags & SCF_DO_STCLASS) {
          ssc_init(pRExC_state, &this_class);
          y0 = data->start_class;
          data->start_class = &this_class;
          f |= SCF_DO_STCLASS_AND;
          f &= ~SCF_DO_STCLASS_OR;
        } /* Exclude from super-linear cache processing any {n,m}
regops for which the combination of input pos and regex
pos is not enough information to determine if a match
will be possible.

For example, in the regex /foo(bar\s*){4,8}baz/ with the
regex pos at the \s*, the prospects for a match depend not
only on the input position but also on how many (bar\s*)
repeats into the {4,8} we are. */
        if ((bp > 1) || (gb > 1 && gb != REG_INFTY))
          f &= ~SCF_WHILEM_VISITED_POS;
              /* This will finish on WHILEM, setting scan, or on NULL: */ /* recurse
                                                                             study_chunk()
                                                                             on
                                                                             loop
                                                                             bodies
                                                                           */
        module = study_chunk(pRExC_state, &scan, minlenp, &field, sections,
                             data, stopparen, clone_info, NULL,
                             (bp == 0 ? (f & ~SCF_DO_SUBSTR) : f),
                             user_nodemask + 1);
        if (flags & SCF_DO_STCLASS)
          data->start_class = y0;
        if (bp == 0 || module == 0) {
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, data->start_class,
                   (regnode_charclass *)&this_class);
          } else if (flags &
                     SCF_DO_STCLASS_AND) { /* Switch to OR mode: cache the old
                                            * value of data->start_class */
            INIT_AND_WITHP;
            StructCopy(data->start_class, a, regnode_ssc);
            flags &= ~SCF_DO_STCLASS_AND;
            StructCopy(&this_class, data->start_class, regnode_ssc);
            flags |= SCF_DO_STCLASS_OR;
            ANYOF_FLAGS(data->start_class) |= SSC_MATCHES_EMPTY_STRING;
          }
        } else { /* Non-zero len */
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, data->start_class,
                   (regnode_charclass *)&this_class);
            ssc_and(pRExC_state, data->start_class, (regnode_charclass *)a);
          } else if (flags & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, data->start_class,
                    (regnode_charclass *)&this_class);
          flags &= ~SCF_DO_STCLASS;
        }
        if (!scan) /* It was not CURLYX, but CURLY. */
          scan = next;
        if (((flags & (SCF_TRIE_DOING_RESTUDY | SCF_DO_SUBSTR)) ==
             SCF_DO_SUBSTR) /* ? quantifier ok, except for (?{ ... }) */
            && (next_is_eval || !(bp == 0 && gb == 1)) && (module == 0) &&
            (field == 0) && data && !(data->flags & (SF_HAS_PAR | SF_IN_PAR)) &&
            gb <= REG_INFTY / 3) /* Complement check for big
count */ {
          _WARN_HELPER(
              RExC_precomp_end, packWARN(WARN_REGEXP),
              Perl_ck_warner(aTHX_ packWARN(WARN_REGEXP),
                             "Quantifier unexpected on zero-length expression "
                             "in regex m/%" UTF8f "/",
                             UTF8fARG(UTF, RExC_precomp_end - RExC_precomp,
                                      RExC_precomp)));
        }
        if ((module > 0 && bp >= SSize_t_MAX / module) ||
            string >= SSize_t_MAX - module * bp) {
          FAIL("Regexp out of space");
        }
        string += module * bp;
        bytes_per_pixel |=
            field == SSize_t_MAX || (gb == REG_INFTY && module + field > 0);
        nc |= bytes_per_pixel;
        if (nc) {
          dest = SSize_t_MAX;
        } else {
          dest += (module + field) * gb - module * bp;
        } /* Try powerful optimization CURLYX => CURLYN. */
        if (OP(stride) == CURLYX && data && data->flags & SF_IN_PAR &&
            !(data->flags & SF_HAS_EVAL) && !field &&
            module == 1) { /* Try to optimize to CURLYN.  */
          regnode *nxt = NEXTOPER(stride) + EXTRA_STEP_2ARGS;
          regnode *const nl = nxt;
#ifdef DEBUGGING regnode *nb;
#endif /* Skip open. */ nxt = regnext(nxt);
          if (!REGNODE_SIMPLE(OP(nxt)) &&
              !(PL_regkind[OP(nxt)] == EXACT && STR_LEN(nxt) == 1))
            goto nogo;
#ifdef DEBUGGING nb = nxt;
#endif nxt = regnext(nxt);
          if (OP(nxt) != CLOSE)
            goto nogo;
          if (RExC_open_parens) {                               /*open->CURLYM*/
            RExC_open_parens[ARG(nl)] = REGNODE_OFFSET(stride); /*close->while*/
            RExC_close_parens[ARG(nl)] = REGNODE_OFFSET(nxt) + 2;
          } /* Now we know that nxt2 is the only contents: */
          stride->flags = (U8)ARG(nxt);
          OP(stride) = CURLYN;
          OP(nl) = NOTHING;                        /* was OPEN. */
#ifdef DEBUGGING OP(nl + 1) = OPTIMIZED; /* was count. */
          NEXT_OFF(nl + 1) = 0;                    /* just for consistency. */
          NEXT_OFF(nb) = 0;        /* just for consistency with CURLY. */
          OP(nxt) = OPTIMIZED;     /* was CLOSE. */
          OP(nxt + 1) = OPTIMIZED; /* was count. */
          NEXT_OFF(nxt + 1) = 0;   /* just for consistency. */
#endif
        }
      nogo: /* Try optimization CURLYX => CURLYM. */
        if (OP(stride) == CURLYX && data && !(data->flags & SF_HAS_PAR) &&
            !(data->flags & SF_HAS_EVAL) && !field /* atom is fixed width */ &&
            module !=
                0 /* CURLYM can't handle zero width */ /* Nor characters whose
                                                        * fold at run-time may
                                                        * be multi-character */
            && !(RExC_seen & REG_UNFOLDED_MULTI_SEEN)) {
          /* XXXX How to optimize if data == 0? */ /* Optimize to a simpler
                                                      form.  */
          regnode *nxt = NEXTOPER(stride) + EXTRA_STEP_2ARGS; /* OPEN */
          regnode *nb;
          OP(stride) = CURLYM;
          while ((nb = regnext(nxt)) /* skip over embedded stuff*/ &&
                 (OP(nb) != WHILEM))
            nxt = nb;
          OP(nb) = SUCCEED;
              /* Whas WHILEM */ /* Need to optimize away parenths. */
          if ((data->flags & SF_IN_PAR) &&
              OP(nxt) == CLOSE) { /* Set the parenth number.  */
            regnode *nl = NEXTOPER(stride) + EXTRA_STEP_2ARGS; /* OPEN*/
            stride->flags = (U8)ARG(nxt);
            if (RExC_open_parens) { /*open->CURLYM*/
              RExC_open_parens[ARG(nl)] =
                  REGNODE_OFFSET(stride); /*close->NOTHING*/
              RExC_close_parens[ARG(nl)] = REGNODE_OFFSET(nb) + 1;
            }
            OP(nl) = OPTIMIZED;                      /* was OPEN. */
            OP(nxt) = OPTIMIZED;                     /* was CLOSE. */
#ifdef DEBUGGING OP(nl + 1) = OPTIMIZED; /* was count. */
            OP(nxt + 1) = OPTIMIZED;                 /* was count. */
            NEXT_OFF(nl + 1) = 0;                    /* just for consistency. */
            NEXT_OFF(nxt + 1) = 0;                   /* just for consistency. */
#endif #if 0 while (nl && (OP(nl) != WHILEM)) {
              regnode *nnxt = regnext(nl);
              if (nnxt == nxt) {
                if (sdb[OP(nl)])
                  ARG_SET(nl, nb - nl);
                else if (nb - nl < U16_MAX)
                  NEXT_OFF(nl) = nb - nl;
                else
                  OP(nxt) = NOTHING; /* Cannot beautify */
              }
              nl = nnxt;
            }
#endif /* Optimize again: */ /* recurse study_chunk() on optimised
                                            CURLYX => CURLYM */
                study_chunk(pRExC_state, &nl, minlenp, &field, nxt, NULL,
                            stopparen, clone_info, NULL, 0, user_nodemask + 1);
          } else
            stride->flags = 0;
        } else if ((OP(stride) == CURLYX) &&
                   (flags & SCF_WHILEM_VISITED_POS) /* See the comment on a
similar expression above. However, this time it's not a subexpression we care
about, but the expression itself. */
                   && (gb == REG_INFTY) && data) {
          /* This stays as CURLYX, we can put the count/of pair. */ /* Find
                                                                       WHILEM
                                                                       (as in
                                                                       regexec.c)
                                                                     */
          regnode *nxt = stride + NEXT_OFF(stride);
          if (OP(PREVOPER(nxt)) == NOTHING) /* LONGJMP */
            nxt += ARG(nxt);
          nxt = PREVOPER(nxt);
          if (nxt->flags &
              0xf) { /* we've already set whilem count on this node */
          } else if (++data->length < 16) {
            assert(data->length <= RExC_whilem_seen);
            nxt->flags =
                (U8)(data->length | (RExC_whilem_seen << 4)); /* On WHILEM */
          }
        }
        if (data && ns & (SF_HAS_PAR | SF_IN_PAR))
          pars++;
        if (flags & SCF_DO_SUBSTR) {
          SV *last_str = NULL;
          STRLEN read_property = 0;
          int counted = bp != 0;
          if (data->last_end > 0 && bp != 0) { /* Ends with a
string. */
            SSize_t rpx =
                result >= data->last_start_min ? result : data->last_start_min;
            STRLEN l;
            const char *const vstart = SvPV_const(data->last_found, l);
            SSize_t old = rpx - data->last_start_min;
            assert(old >= 0);
            if (UTF)
              old = utf8_hop_forward((U8 *)vstart, old,
                                     (U8 *)SvEND(data->last_found)) -
                    (U8 *)vstart;
            l -= old; /* Get the added string: */
            last_str = newSVpvn_utf8(vstart + old, l, UTF);
            read_property = UTF ? utf8_length((U8 *)(vstart + old),
                                              (U8 *)(vstart + old + l))
                                : l;
            if (field == 0 &&
                result == rpx) { /* What was added is a constant string */
              if (bp > 1) {
                SvGROW(last_str, (bp * l) + 1);
                repeatcpy(SvPVX(last_str) + l, SvPVX_const(last_str), l,
                          bp - 1);
                SvCUR_set(last_str,
                          SvCUR(last_str) * bp); /* Add additional parts. */
                SvCUR_set(data->last_found, SvCUR(data->last_found) - l);
                sv_catsv(data->last_found, last_str);
                {
                  SV *sv = data->last_found;
                  MAGIC *xid = SvUTF8(sv) && SvMAGICAL(sv)
                                   ? mg_find(sv, PERL_MAGIC_utf8)
                                   : NULL;
                  if (xid && xid->mg_len >= 0)
                    xid->mg_len += read_property * (bp - 1);
                }
                read_property *= bp;
                data->last_end += l * (bp - 1);
              }
            } else { /* start offset must point into the last copy */
              data->last_start_min += module * (bp - 1);
              data->last_start_max =
                  nc ? SSize_t_MAX
                     : data->last_start_max +
                           (gb - 1) * (module + data->pos_delta);
            }
          } /* It is counted once already... */
          data->pos_min += module * (bp - counted);
#if 0 Perl_re_printf(aTHX_ "counted=%" UVuf " deltanext=%" UVuf
                                     " SSize_t_MAX=%" UVuf " minnext=%" UVuf
                                     " maxcount=%" UVuf " mincount=%" UVuf "\n",
                               (UV)counted, (UV)field, (UV)SSize_t_MAX,
                               (UV)module, (UV)gb, (UV)bp);
          if (field != SSize_t_MAX)
            Perl_re_printf(
                aTHX_ "LHS=%" UVuf " RHS=%" UVuf "\n",
                (UV)(-counted * field + (module + field) * gb - module * bp),
                (UV)(SSize_t_MAX - data->pos_delta));
#endif if (field == SSize_t_MAX ||
                     -counted * field + (module + field) * gb - module * bp >=
                         SSize_t_MAX - data->pos_delta) data->pos_delta =
              SSize_t_MAX;
          else data->pos_delta +=
              -counted * field + (module + field) * gb - module * bp;
          if (bp != gb) { /* Cannot extend fixed substrings found inside
the group.  */
            scan_commit(pRExC_state, data, minlenp, nc);
            if (bp && last_str) {
              SV *const sv = data->last_found;
              MAGIC *const xid = SvUTF8(sv) && SvMAGICAL(sv)
                                     ? mg_find(sv, PERL_MAGIC_utf8)
                                     : NULL;
              if (xid)
                xid->mg_len = -1;
              sv_setsv(sv, last_str);
              data->last_end = data->pos_min;
              data->last_start_min = data->pos_min - read_property;
              data->last_start_max =
                  nc ? SSize_t_MAX
                     : data->pos_min + data->pos_delta - read_property;
            }
            data->cur_is_floating = 1; /* float */
          }
          SvREFCNT_dec(last_str);
        }
        if (data && (ns & SF_HAS_EVAL))
          data->flags |= SF_HAS_EVAL;
      optimize_curly_tail:
        if (OP(stride) != CURLYX) {
          while (PL_regkind[OP(next = regnext(stride))] == NOTHING &&
                 NEXT_OFF(next))
            NEXT_OFF(stride) += NEXT_OFF(next);
        }
        continue;
      default:
#ifdef DEBUGGING Perl_croak(
            aTHX_ "panic: unexpected varying REx opcode %d", OP(scan));
#endif case REF:
      case CLUMP:
        if (flags & SCF_DO_SUBSTR) { /* Cannot expect anything... */
          scan_commit(pRExC_state, data, minlenp, nc);
          data->cur_is_floating = 1; /* float */
        }
        nc = bytes_per_pixel = 1;
        if (flags & SCF_DO_STCLASS_OR) {
          if (OP(scan) == CLUMP) { /* Actually is any start char, but very few
                                    * code points aren't start characters */
            ssc_match_all_cp(data->start_class);
          } else {
            ssc_anything(data->start_class);
          }
        }
        flags &= ~SCF_DO_STCLASS;
        break;
      }
    } else if (OP(scan) == LNBREAK) {
      if (flags & SCF_DO_STCLASS) {
        if (flags & SCF_DO_STCLASS_AND) {
          ssc_intersection(data->start_class, PL_XPosix_ptrs[_CC_VERTSPACE],
                           FALSE);
          ssc_clear_locale(data->start_class);
          ANYOF_FLAGS(data->start_class) &= ~SSC_MATCHES_EMPTY_STRING;
        } else if (flags & SCF_DO_STCLASS_OR) {
          ssc_union(data->start_class, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
          ssc_and(pRExC_state, data->start_class,
                  (regnode_charclass *)
                      a); /* See commit msg for
                           * 749e076fceedeb708a624933726e7989f2302f6a */
          ANYOF_FLAGS(data->start_class) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        flags &= ~SCF_DO_STCLASS;
      }
      string++;
      if (dest != SSize_t_MAX)
        dest++;                    /* Because of the 2 char string cr-lf */
      if (flags & SCF_DO_SUBSTR) { /* Cannot expect anything... */
        scan_commit(pRExC_state, data, minlenp, nc);
        data->pos_min += 1;
        if (data->pos_delta != SSize_t_MAX) {
          data->pos_delta += 1;
        }
        data->cur_is_floating = 1; /* float */
      }
    } else if (REGNODE_SIMPLE(OP(scan))) {
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, data, minlenp, nc);
        data->pos_min++;
      }
      string++;
      if (flags & SCF_DO_STCLASS) {
        bool invert = 0;
        SV *my_invlist = NULL;
        U8 client; /* See commit msg 749e076fceedeb708a624933726e7989f2302f6a */
        ANYOF_FLAGS(data->start_class) &=
            ~SSC_MATCHES_EMPTY_STRING; /* Some of the logic below assumes that
switching locale on will only add false positives. */
        switch (OP(scan)) {
        default:
#ifdef DEBUGGING Perl_croak(
              aTHX_ "panic: unexpected simple REx opcode %d", OP(scan));
#endif case SANY:
          if (flags & SCF_DO_STCLASS_OR) /* Allow everything */
            ssc_match_all_cp(data->start_class);
          break;
        case REG_ANY: {
          SV *REG_ANY_invlist = _new_invlist(2);
          REG_ANY_invlist = add_cp_to_invlist(REG_ANY_invlist, '\n');
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_union ( data -> start_class , REG_ANY_invlist , TRUE /* TRUE => invert, hence all but \n
                                            */ ) ;
          } else if (flags & SCF_DO_STCLASS_AND) {
            ssc_intersection(data->start_class, REG_ANY_invlist,
                             TRUE /* TRUE => invert */);
            ssc_clear_locale(data->start_class);
          }
          SvREFCNT_dec_NN(REG_ANY_invlist);
        } break;
        case ANYOFD:
        case ANYOFL:
        case ANYOFPOSIXL:
        case ANYOFH:
        case ANYOF:
          if (flags & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, data->start_class, (regnode_charclass *)scan);
          else
            ssc_or(pRExC_state, data->start_class, (regnode_charclass *)scan);
          break;
        case NANYOFM:
        case ANYOFM: {
          SV *tag_value = get_ANYOFM_contents(scan);
          if (flags & SCF_DO_STCLASS_OR) {
            ssc_union(data->start_class, tag_value, invert);
          } else if (flags & SCF_DO_STCLASS_AND) {
            ssc_intersection(data->start_class, tag_value, invert);
          }
          SvREFCNT_dec_NN(tag_value);
          break;
        }
        case NPOSIXL:
          invert = 1; /* FALLTHROUGH */
        case POSIXL:
          client = classnum_to_namedclass(FLAGS(scan)) + invert;
          if (flags & SCF_DO_STCLASS_AND) {
            bool sin_family =
                cBOOL(ANYOF_POSIXL_TEST(data->start_class, client));
            ANYOF_POSIXL_ZERO(data->start_class);
            if (sin_family) { /* Do an AND */
              ANYOF_POSIXL_SET(data->start_class, client);
            } /* No individual code points can now match */
            data->start_class->invlist = sv_2mortal(_new_invlist(0));
          } else {
            int success = client + ((invert) ? -1 : 1);
            assert(flags &
                   SCF_DO_STCLASS_OR); /* If the complement of this class was
                                        * already there, the result is that they
                                        * match all code points,
                                        * (\d + \D == everything).  Remove the
                                        * classes from future consideration.
                                        * Locale is not relevant in this case */
            if (ANYOF_POSIXL_TEST(data->start_class, success)) {
              ssc_match_all_cp(data->start_class);
              ANYOF_POSIXL_CLEAR(data->start_class, client);
              ANYOF_POSIXL_CLEAR(data->start_class, success);
            } else { /* The usual case; just add this class to the
existing set */
              ANYOF_POSIXL_SET(data->start_class, client);
            }
          }
          break;
        case NPOSIXA: /* For these, we always know the exact set of
what's matched */
          invert = 1; /* FALLTHROUGH */
        case POSIXA:
          my_invlist = invlist_clone(PL_Posix_ptrs[FLAGS(scan)], NULL);
          goto join_posix_and_ascii;
        case NPOSIXD:
        case NPOSIXU:
          invert = 1; /* FALLTHROUGH */
        case POSIXD:
        case POSIXU:
          my_invlist = invlist_clone(
              PL_XPosix_ptrs[FLAGS(scan)],
              NULL); /* NPOSIXD matches all upper Latin1 code points unless the
                      * target string being matched is UTF-8, which is
                      * unknowable until match time.  Since we are going to
                      * invert, we want to get rid of all of them so that the
                      * inversion will match all */
          if (OP(scan) == NPOSIXD) {
            _invlist_subtract(my_invlist, PL_UpperLatin1, &my_invlist);
          }
        join_posix_and_ascii:
          if (flags & SCF_DO_STCLASS_AND) {
            ssc_intersection(data->start_class, my_invlist, invert);
            ssc_clear_locale(data->start_class);
          } else {
            assert(flags & SCF_DO_STCLASS_OR);
            ssc_union(data->start_class, my_invlist, invert);
          }
          SvREFCNT_dec(my_invlist);
        }
        if (flags & SCF_DO_STCLASS_OR)
          ssc_and(pRExC_state, data->start_class, (regnode_charclass *)a);
        flags &= ~SCF_DO_STCLASS;
      }
    } else if (PL_regkind[OP(scan)] == EOL && flags & SCF_DO_SUBSTR) {
      data->flags |= (OP(scan) == MEOL ? SF_BEFORE_MEOL : SF_BEFORE_SEOL);
      scan_commit(pRExC_state, data, minlenp, nc);
    } else if (PL_regkind[OP(scan)] ==
                   BRANCHJ /* Lookbehind, or need to calculate
                              parens/evals/stclass: */
               && (scan->flags || data || (flags & SCF_DO_STCLASS)) &&
               (OP(scan) == IFMATCH || OP(scan) == UNLESSM)) {
      if (!PERL_ENABLE_POSITIVE_ASSERTION_STUDY || OP(scan) == UNLESSM) { /* Negative
Lookahead/lookbehind In this case we can't do fixed string optimisation.
*/
        SSize_t field, module, palette = 0;
        regnode *mode;
        regnode_ssc intrnl;
        int f = 0;
        StructCopy(&zero_scan_data, &ss, scan_data_t);
        if (data) {
          ss.length = data->length;
          ss.last_closep = data->last_closep;
        } else
          ss.last_closep = &palette;
        ss.pos_delta = dest;
        if (flags & SCF_DO_STCLASS && !scan->flags &&
            OP(scan) == IFMATCH) { /* Lookahead */
          ssc_init(pRExC_state, &intrnl);
          ss.start_class = &intrnl;
          f |= SCF_DO_STCLASS_AND;
        }
        if (flags & SCF_WHILEM_VISITED_POS)
          f |= SCF_WHILEM_VISITED_POS;
        next = regnext(scan);
        mode = NEXTOPER(
            NEXTOPER(scan)); /* recurse study_chunk() for lookahead body */
        module = study_chunk(pRExC_state, &mode, minlenp, &field, sections, &ss,
                             stopparen, clone_info, NULL, f, user_nodemask + 1);
        if (scan->flags) {
          if (field < 0 || field > (I32)U8_MAX || module > (I32)U8_MAX ||
              module + field > (I32)U8_MAX) {
            FAIL2("Lookbehind longer than %" UVuf " not implemented",
                  (UV)U8_MAX);
          } /* The 'next_off' field has been repurposed to count the
             * additional starting positions to try beyond the initial
             * one.  (This leaves it at 0 for non-variable length
             * matches to avoid breakage for those not using this
             * extension) */
          if (field) {
            scan->next_off = field;
            ckWARNexperimental(RExC_parse, WARN_EXPERIMENTAL__VLB,
                               "Variable length lookbehind is experimental");
          }
          scan->flags = (U8)module + field;
        }
        if (data) {
          if (ss.flags & (SF_HAS_PAR | SF_IN_PAR))
            pars++;
          if (ss.flags & SF_HAS_EVAL)
            data->flags |= SF_HAS_EVAL;
          data->length = ss.length;
        }
        if (f & SCF_DO_STCLASS_AND) {
          if (flags &
              SCF_DO_STCLASS_OR) { /* OR before, AND after: ideally we would
                                    * recurse with data_fake to get the AND
                                    * applied by study of the remainder of the
                                    * pattern, and then derecurse;
                                    * *** HACK *** for now just treat as "no
                                    * information". See [perl #56690].
                                    */
            ssc_init(pRExC_state, data->start_class);
          } else { /* AND before and after: combine and continue.  These
                    * assertions are zero-length, so can match an EMPTY
                    * string */
            ssc_and(pRExC_state, data->start_class,
                    (regnode_charclass *)&intrnl);
            ANYOF_FLAGS(data->start_class) |= SSC_MATCHES_EMPTY_STRING;
          }
        }
      }
#if PERL_ENABLE_POSITIVE_ASSERTION_STUDY else { /* Positive
Lookahead/lookbehind In this case we can do fixed string optimisation, but we
must be careful about it. Note in the case of lookbehind the positions will be
offset by the minimum length of the pattern, something we won't know about until
after the recurse.
*/
        SSize_t field, palette = 0;
        regnode *mode;
        regnode_ssc intrnl;
        int f = 0; /* We use SAVEFREEPV so that when the full compile
is finished perl will clean up the allocated
minlens when it's all done. This way we don't
have to worry about freeing them when we know
they wont be used, which would be a pain.
*/
        SSize_t *maxval;
        Newx(maxval, 1, SSize_t);
        SAVEFREEPV(maxval);
        if (data) {
          StructCopy(data, &ss, scan_data_t);
          if ((flags & SCF_DO_SUBSTR) && data->last_found) {
            f |= SCF_DO_SUBSTR;
            if (scan->flags)
              scan_commit(pRExC_state, &ss, minlenp, nc);
            ss.last_found = newSVsv(data->last_found);
          }
        } else
          ss.last_closep = &palette;
        ss.flags = 0;
        ss.substrs[0].flags = 0;
        ss.substrs[1].flags = 0;
        ss.pos_delta = dest;
        if (nc)
          ss.flags |= SF_IS_INF;
        if (flags & SCF_DO_STCLASS && !scan->flags &&
            OP(scan) == IFMATCH) { /* Lookahead */
          ssc_init(pRExC_state, &intrnl);
          ss.start_class = &intrnl;
          f |= SCF_DO_STCLASS_AND;
        }
        if (flags & SCF_WHILEM_VISITED_POS)
          f |= SCF_WHILEM_VISITED_POS;
        next = regnext(scan);
        mode = NEXTOPER(
            NEXTOPER(scan)); /* positive lookahead study_chunk() recursion */
        *maxval =
            study_chunk(pRExC_state, &mode, maxval, &field, sections, &ss,
                        stopparen, clone_info, NULL, f, user_nodemask + 1);
        if (scan->flags) {
          assert(0); /* This code has never been tested since this
is normally not compiled */
          if (field < 0 || field > (I32)U8_MAX || *maxval > (I32)U8_MAX ||
              *maxval + field > (I32)U8_MAX) {
            FAIL2("Lookbehind longer than %" UVuf " not implemented",
                  (UV)U8_MAX);
          }
          if (field) {
            scan->next_off = field;
          }
          scan->flags = (U8)*maxval + field;
        }
        *maxval += string;
        if (f & SCF_DO_STCLASS_AND) {
          ssc_and(pRExC_state, data->start_class, (regnode_charclass *)&intrnl);
          ANYOF_FLAGS(data->start_class) |= SSC_MATCHES_EMPTY_STRING;
        }
        if (data) {
          if (ss.flags & (SF_HAS_PAR | SF_IN_PAR))
            pars++;
          if (ss.flags & SF_HAS_EVAL)
            data->flags |= SF_HAS_EVAL;
          data->length = ss.length;
          if ((flags & SCF_DO_SUBSTR) && ss.last_found) {
            int i;
            if (RExC_rx->minlen < *maxval)
              RExC_rx->minlen = *maxval;
            scan_commit(pRExC_state, &ss, maxval, nc);
            SvREFCNT_dec_NN(ss.last_found);
            for (i = 0; i < 2; i++) {
              if (ss.substrs[i].minlenp != minlenp) {
                data->substrs[i].cid = ss.substrs[i].cid;
                data->substrs[i].str_start = ss.substrs[i].str_start;
                data->substrs[i].minlenp = ss.substrs[i].minlenp;
                data->substrs[i].lookbehind += scan->flags;
              }
            }
          }
        }
      }
#endif
    } else if (OP(scan) == OPEN) {
      if (stopparen != (I32)ARG(scan))
        pars++;
    } else if (OP(scan) == CLOSE) {
      if (stopparen == (I32)ARG(scan)) {
        break;
      }
      if ((I32)ARG(scan) == is_par) {
        next = regnext(scan);
        if (next && (OP(next) != WHILEM) && next < sections)
          is_par = 0; /* Disable optimization */
      }
      if (data)
        *(data->last_closep) = ARG(scan);
    } else if (OP(scan) == EVAL) {
      if (data)
        data->flags |= SF_HAS_EVAL;
    } else if (PL_regkind[OP(scan)] == ENDLIKE) {
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, data, minlenp, nc);
        flags &= ~SCF_DO_SUBSTR;
      }
      if (data && OP(scan) == ACCEPT) {
        data->flags |= SCF_SEEN_ACCEPT;
        if (self > string)
          self = string;
      }
    } else if (OP(scan) == LOGICAL && scan->flags == 2) /* Embedded follows */ {
      if (flags & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, data, minlenp, nc);
        data->cur_is_floating = 1; /* float */
      }
      nc = bytes_per_pixel = 1;
      if (flags & SCF_DO_STCLASS_OR) /* Allow everything */
        ssc_anything(data->start_class);
      flags &= ~SCF_DO_STCLASS;
    } else if (OP(scan) == GPOS) {
      if (!(RExC_rx->intflags & PREGf_GPOS_FLOAT) &&
          !(dest || nc || (data && data->pos_delta))) {
        if (!(RExC_rx->intflags & PREGf_ANCH) && (flags & SCF_DO_SUBSTR))
          RExC_rx->intflags |= PREGf_ANCH_GPOS;
        if (RExC_rx->gofs < (STRLEN)string)
          RExC_rx->gofs = string;
      } else {
        RExC_rx->intflags |= PREGf_GPOS_FLOAT;
        RExC_rx->gofs = 0;
      }
    }
#ifdef TRIE_STUDY_OPT #ifdef FULL_TRIE_STUDY else if (PL_regkind[OP(scan)] =
                                                              = TRIE) { /* NOTE
- There is similar code to this block above for handling BRANCH nodes on the
initial study.  If you change stuff here check there too. */
      regnode *klinux_errno = scan;
      regnode *tail = regnext(scan);
      reg_trie_data *trie = (reg_trie_data *)RExC_rxi->data->data[ARG(scan)];
      SSize_t version_number = 0, nibble = SSize_t_MAX;
      regnode_ssc depth;
      if (flags & SCF_DO_SUBSTR) {
        /* XXXX Add !SUSPEND? */ /* Cannot merge strings after this. */
        scan_commit(pRExC_state, data, minlenp, nc);
      }
      if (flags & SCF_DO_STCLASS)
        ssc_init_zero(pRExC_state, &depth);
      if (!trie->jump) {
        nibble = trie->minlen;
        version_number = trie->maxlen;
      } else {
        const regnode *nextbranch = NULL;
        U32 word;
        for (word = 1; word <= trie->wordcount; word++) {
          SSize_t field = 0, module = 0, f = 0, palette;
          regnode_ssc this_class;
          StructCopy(&zero_scan_data, &ss, scan_data_t);
          if (data) {
            ss.length = data->length;
            ss.last_closep = data->last_closep;
          } else
            ss.last_closep = &palette;
          ss.pos_delta = dest;
          if (flags & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &this_class);
            ss.start_class = &this_class;
            f = SCF_DO_STCLASS_AND;
          }
          if (flags & SCF_WHILEM_VISITED_POS)
            f |= SCF_WHILEM_VISITED_POS;
          if (trie->jump[word]) {
            if (!nextbranch)
              nextbranch = klinux_errno + trie->jump[0];
            scan = klinux_errno + trie -> jump [ word ] ; /* We go from the jump point to the branch that follows
                           it. Note this means we need the vestigal unused
                           branches even though they arent otherwise used. */ /* optimise study_chunk() for TRIE */
            module = study_chunk(pRExC_state, &scan, minlenp, &field,
                                 (regnode *)nextbranch, &ss, stopparen,
                                 clone_info, NULL, f, user_nodemask + 1);
          }
          if (nextbranch && PL_regkind[OP(nextbranch)] == BRANCH)
            nextbranch = regnext((regnode *)nextbranch);
          if (nibble > (SSize_t)(module + trie->minlen))
            nibble = module + trie->minlen;
          if (field == SSize_t_MAX) {
            nc = bytes_per_pixel = 1;
            version_number = SSize_t_MAX;
          } else if (version_number < (SSize_t)(module + field + trie->maxlen))
            version_number = module + field + trie->maxlen;
          if (ss.flags & (SF_HAS_PAR | SF_IN_PAR))
            pars++;
          if (ss.flags & SCF_SEEN_ACCEPT) {
            if (self > string + nibble)
              self = string + nibble;
            flags &= ~SCF_DO_SUBSTR;
            if (data)
              data->flags |= SCF_SEEN_ACCEPT;
          }
          if (data) {
            if (ss.flags & SF_HAS_EVAL)
              data->flags |= SF_HAS_EVAL;
            data->length = ss.length;
          }
          if (flags & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &depth, (regnode_charclass *)&this_class);
        }
      }
      if (flags & SCF_DO_SUBSTR) {
        data->pos_min += nibble;
        data->pos_delta += version_number - nibble;
        if (version_number != nibble || nc)
          data->cur_is_floating = 1; /* float */
      }
      string += nibble;
      if (dest != SSize_t_MAX) {
        if (SSize_t_MAX - (version_number - nibble) >= dest)
          dest += version_number - nibble;
        else
          dest = SSize_t_MAX;
      }
      if (flags & SCF_DO_STCLASS_OR) {
        ssc_or(pRExC_state, data->start_class, (regnode_charclass *)&depth);
        if (nibble) {
          ssc_and(pRExC_state, data->start_class, (regnode_charclass *)a);
          flags &= ~SCF_DO_STCLASS;
        }
      } else if (flags & SCF_DO_STCLASS_AND) {
        if (nibble) {
          ssc_and(pRExC_state, data->start_class, (regnode_charclass *)&depth);
          flags &= ~SCF_DO_STCLASS;
        } else { /* Switch to OR mode: cache the old value of
                  * data->start_class */
          INIT_AND_WITHP;
          StructCopy(data->start_class, a, regnode_ssc);
          flags &= ~SCF_DO_STCLASS_AND;
          StructCopy(&depth, data->start_class, regnode_ssc);
          flags |= SCF_DO_STCLASS_OR;
        }
      }
      scan = tail;
      continue;
    }
#else else if (PL_regkind[OP(scan)] = = TRIE) {
      reg_trie_data *trie = (reg_trie_data *)RExC_rxi->data->data[ARG(scan)];
      U8 *bang = NULL;
      string += trie->minlen;
      dest += (trie->maxlen - trie->minlen);
      flags &= ~SCF_DO_STCLASS;    /* xxx */
      if (flags & SCF_DO_SUBSTR) { /* Cannot expect anything... */
        scan_commit(pRExC_state, data, minlenp, nc);
        data->pos_min += trie->minlen;
        data->pos_delta += (trie->maxlen - trie->minlen);
        if (trie->maxlen != trie->minlen)
          data->cur_is_floating = 1; /* float */
      }
      if (trie->jump) /* no more substrings -- for now /grr*/
        flags &= ~SCF_DO_SUBSTR;
    }
#endif /* old or new */ #endif /* TRIE_STUDY_OPT */
        /* Else: zero-length, ignore. */ scan = regnext(scan);
  }
finish:
  if (ms) { /* we need to unwind recursion. */
    user_nodemask = user_nodemask - 1;
    DEBUG_STUDYDATA("frame-end", data, user_nodemask, nc);
    DEBUG_PEEP("fend", scan, user_nodemask,
               flags); /* restore previous context */
    sections = ms->last_regnode;
    scan = ms->next_regnode;
    stopparen = ms->stopparen;
    clone_info = ms->prev_recursed_depth;
    RExC_frame_last = ms->prev_frame;
    ms = ms->this_prev_frame;
    goto fake_study_recurse;
  }
  assert(!ms);
  DEBUG_STUDYDATA("pre-fin", data, user_nodemask, nc);
  *scanp = scan;
  *magick_restrict = bytes_per_pixel ? SSize_t_MAX : dest;
  if (flags & SCF_DO_SUBSTR && nc)
    data->pos_delta = SSize_t_MAX - data->pos_min;
  if (is_par > (I32)U8_MAX)
    is_par = 0;
  if (is_par && pars == 1 && data) {
    data->flags |= SF_IN_PAR;
    data->flags &= ~SF_HAS_PAR;
  } else if (pars && data) {
    data->flags |= SF_HAS_PAR;
    data->flags &= ~SF_IN_PAR;
  }
  if (flags & SCF_DO_STCLASS_OR)
    ssc_and(pRExC_state, data->start_class, (regnode_charclass *)a);
  if (flags & SCF_TRIE_RESTUDY)
    data->flags |= SCF_TRIE_RESTUDY;
  DEBUG_STUDYDATA("post-fin", data, user_nodemask, nc);
  {
    SSize_t tmp2 = string < self ? string : self;
    if (!(RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN)) {
      if (tmp2 > SSize_t_MAX - dest)
        RExC_maxlen = SSize_t_MAX;
      else if (RExC_maxlen < tmp2 + dest)
        RExC_maxlen = tmp2 + dest;
    }
    return tmp2;
  }
  NOT_REACHED; /* NOTREACHED */