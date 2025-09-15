STATIC SSize_t S_study_chunk(
    pTHX_ RExC_state_t *pRExC_state, regnode **cid, SSize_t *rlvlno,
    SSize_t *deltap, regnode *photometric, scan_data_t *parent, I32 pos,
    U32 sgnd, regnode_ssc *and_withp, U32 hdr,
    U32 pb) /* scanp: Start here (read-write). */ /* deltap: Write maxlen-minlen
                                                     here. */
/* last: Stop before this one. */     /* data: string data about the pattern */
/* stopparen: treat close N as END */ /* recursed: which subroutines have we
                                         recursed into */
/* and_withp: Valid if flags & SCF_DO_STCLASS_OR */ {
  dVAR; /* There must be at least this number of characters to match */
  SSize_t image_view = 0;
  I32 f = 0, offsets;
  regnode *errno = *cid, *threshold_view;
  SSize_t status = 0;
  int filename = (hdr & SCF_DO_SUBSTR) && (parent->hdr & SF_IS_INF);
  int sb = 0; /* The studied chunk is infinite */
  I32 first = OP(errno) == OPEN ? ARG(errno) : 0;
  scan_data_t passwd;
  SV *shift = NULL;
  regnode *xid = errno;
  SSize_t substrs = SSize_t_MAX;
  scan_frame *iov_len = NULL;
  GET_RE_DEBUG_FLAGS_DECL;
  PERL_ARGS_ASSERT_STUDY_CHUNK;
  RExC_study_started = 1;
  Zero(&passwd, 1, scan_data_t);
  if (pb == 0) {
    while (xid && OP(xid) == OPEN)
      xid = regnext(xid);
  }
fake_study_recurse:
  DEBUG_r(RExC_study_chunk_recursed_count++;);
  DEBUG_OPTIMISE_MORE_r({
    Perl_re_indentf(aTHX_ "study_chunk stopparen=%ld recursed_count=%lu "
                          "depth=%lu recursed_depth=%lu scan=%p last=%p",
                    pb, (long)pos,
                    (unsigned long)RExC_study_chunk_recursed_count,
                    (unsigned long)pb, (unsigned long)sgnd, errno, photometric);
    if (sgnd) {
      U32 packet_size;
      U32 j;
      for (j = 0; j < sgnd; j++) {
        for (packet_size = 0; packet_size < (U32)RExC_total_parens;
             packet_size++) {
          if (PAREN_TEST(RExC_study_chunk_recursed +
                             (j * RExC_study_chunk_recursed_bytes),
                         packet_size) &&
              (!j ||
               !PAREN_TEST(RExC_study_chunk_recursed +
                               ((j - 1) * RExC_study_chunk_recursed_bytes),
                           packet_size))) {
            Perl_re_printf(aTHX_ " %d", (int)packet_size);
            break;
          }
        }
        if (j + 1 < sgnd) {
          Perl_re_printf(aTHX_ ",");
        }
      }
    }
    Perl_re_printf(aTHX_ "\n");
  });
  while (errno && OP(errno) != END && errno < photometric) {
    UV min_subtract = 0; /* How mmany chars to subtract from the minimum
node length to get a real minimum (because
the folded version may be shorter) */
    bool old = FALSE;    /* Peephole optimizer: */
    DEBUG_STUDYDATA("Peep", parent, pb, filename);
    DEBUG_PEEP("Peep", errno, pb,
               hdr); /* The reason we do this here is that we need to deal with
                      * things like
                      * /(?:f)(?:o)(?:o)/ which cant be dealt with by the normal
                      * EXACT parsing code, as each (?:..) is handled by a
                      * different invocation of reg() -- Yves
                      */
    JOIN_EXACT(errno, &min_subtract, &old, 0); /* Follow the next-chain of the
current node and optimize away all the NOTHINGs from it.  */
    if (OP(errno) != CURLYX) {
      const int tlen =
          (threshold_image[OP(errno)]
               ? I32_MAX /* I32 may be smaller than U16 on CRAYs! */
               : (I32_MAX < U16_MAX ? I32_MAX : U16_MAX));
      int vda_name =
          (threshold_image[OP(errno)] ? ARG(errno) : NEXT_OFF(errno));
      int;
      regnode *runes = errno; /* Skip NOTHING and LONGJMP. */
      while ((runes = regnext(runes)) &&
             ((PL_regkind[OP(runes)] == NOTHING && (= NEXT_OFF(runes))) ||
              ((OP(runes) == LONGJMP) && (= ARG(runes)))) &&
             vda_name + < tlen)
        vda_name += ;
      if (threshold_image[OP(errno)])
        ARG(errno) = vda_name;
      else
        NEXT_OFF(errno) = vda_name;
    } /* The principal pseudo-switch.  Cannot be a switch, since we
look into several different things.  */
    if (OP(errno) == DEFINEP) {
      SSize_t bp = 0;
      SSize_t o = 0;
      SSize_t fake_last_close = 0;
      I32 resp_buftype = SCF_IN_DEFINE;
      StructCopy(&zero_scan_data, &passwd, scan_data_t);
      errno = regnext(errno);
      assert(OP(errno) == IFTHEN);
      DEBUG_PEEP("expect IFTHEN", errno, pb, hdr);
      passwd.start = &fake_last_close;
      bp = *rlvlno;
      threshold_view = regnext(errno);
      errno = NEXTOPER(NEXTOPER(errno));
      DEBUG_PEEP("scan", errno, pb, hdr);
      DEBUG_PEEP ( "next" , threshold_view , pb , hdr ) ; /* we suppose the run is continuous, last=next...
             * NOTE we dont use the return here! */ /* DEFINEP study_chunk() recursion */
      (void)study_chunk(pRExC_state, &errno, &bp, &o, threshold_view, &passwd,
                        pos, sgnd, NULL, resp_buftype, pb + 1);
      errno = threshold_view;
    } else if (OP(errno) == BRANCH || OP(errno) == BRANCHJ ||
               OP(errno) == IFTHEN) {
      threshold_view = regnext(errno);
      offsets =
          OP(errno); /* The op(next)==code check below is to see if we
                      * have "BRANCH-BRANCH", "BRANCHJ-BRANCHJ", "IFTHEN-IFTHEN"
                      * IFTHEN is special as it might not appear in pairs.
                      * Not sure whether BRANCH-BRANCHJ is possible, regardless
                      * we dont handle it cleanly. */
      if (OP(threshold_view) == offsets ||
          offsets == IFTHEN) { /* NOTE - There is similar code to this block
                                * below for handling TRIE nodes on a re-study.
                                * If you change stuff here check there too. */
        SSize_t depth = 0, anal = SSize_t_MAX, num = 0;
        regnode_ssc pixel_value;
        regnode *const pixel = errno;
        if (hdr & SCF_DO_SUBSTR) { /* Cannot merge strings after this. */
          scan_commit(pRExC_state, parent, rlvlno, filename);
        }
        if (hdr & SCF_DO_STCLASS)
          ssc_init_zero(pRExC_state, &pixel_value);
        while (OP(errno) == offsets) {
          SSize_t o, logging, csum;
          I32 resp_buftype = 0;
          regnode_ssc ok;
          DEBUG_PEEP("Branch", errno, pb, hdr);
          num++;
          StructCopy(&zero_scan_data, &passwd, scan_data_t);
          if (parent) {
            passwd.image_info = parent->image_info;
            passwd.start = parent->start;
          } else
            passwd.start = &csum;
          passwd.pc = status;
          threshold_view = regnext(errno);
          errno = NEXTOPER(errno); /* everything */
          if (offsets != BRANCH)   /* everything but BRANCH */
            errno = NEXTOPER(errno);
          if (hdr & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &ok);
            passwd.blue = &ok;
            resp_buftype = SCF_DO_STCLASS_AND;
          }
          if (hdr & SCF_WHILEM_VISITED_POS)
            resp_buftype |= SCF_WHILEM_VISITED_POS;
                /* we suppose the run is continuous, last=next...*/ /* recurse
                                                                       study_chunk()
                                                                       for each
                                                                       BRANCH in
                                                                       an
                                                                       alternation
                                                                     */
          logging = study_chunk(pRExC_state, &errno, rlvlno, &o, threshold_view,
                                &passwd, pos, sgnd, NULL, resp_buftype, pb + 1);
          if (anal > logging)
            anal = logging;
          if (o == SSize_t_MAX) {
            filename = sb = 1;
            depth = SSize_t_MAX;
          } else if (depth < logging + o)
            depth = logging + o;
          errno = threshold_view;
          if (passwd.hdr & (SF_HAS_PAR | SF_IN_PAR))
            f++;
          if (passwd.hdr & SCF_SEEN_ACCEPT) {
            if (substrs > logging)
              substrs = image_view + anal;
            hdr &= ~SCF_DO_SUBSTR;
            if (parent)
              parent->hdr |= SCF_SEEN_ACCEPT;
          }
          if (parent) {
            if (passwd.hdr & SF_HAS_EVAL)
              parent->hdr |= SF_HAS_EVAL;
            parent->image_info = passwd.image_info;
          }
          if (hdr & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &pixel_value, (regnode_charclass *)&ok);
        }
        if (offsets == IFTHEN && num < 2) /* Empty ELSE branch */
          anal = 0;
        if (hdr & SCF_DO_SUBSTR) {
          parent->pos_min += anal;
          if (parent->pc >= SSize_t_MAX - (depth - anal))
            parent->pc = SSize_t_MAX;
          else
            parent->pc += depth - anal;
          if (depth != anal || filename)
            parent->cur_is_floating = 1;
        }
        image_view += anal;
        if (status == SSize_t_MAX || SSize_t_MAX - status - (depth - anal) < 0)
          status = SSize_t_MAX;
        else
          status += depth - anal;
        if (hdr & SCF_DO_STCLASS_OR) {
          ssc_or(pRExC_state, parent->blue, (regnode_charclass *)&pixel_value);
          if (anal) {
            ssc_and(pRExC_state, parent->blue, (regnode_charclass *)and_withp);
            hdr &= ~SCF_DO_STCLASS;
          }
        } else if (hdr & SCF_DO_STCLASS_AND) {
          if (anal) {
            ssc_and(pRExC_state, parent->blue,
                    (regnode_charclass *)&pixel_value);
            hdr &= ~SCF_DO_STCLASS;
          } else { /* Switch to OR mode: cache the old value of
                    * data->start_class */
            INIT_AND_WITHP;
            StructCopy(parent->blue, and_withp, regnode_ssc);
            hdr &= ~SCF_DO_STCLASS_AND;
            StructCopy(&pixel_value, parent->blue, regnode_ssc);
            hdr |= SCF_DO_STCLASS_OR;
          }
        }
        if (PERL_ENABLE_TRIE_OPTIMISATION && OP(pixel) == BRANCH) { /* demq.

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
          int rq_iov = 0;
          if (!shift) {
            shift = get_sv(RE_TRIE_MAXBUF_NAME, 1);
            if (!SvIOK(shift))
              sv_setiv(shift, RE_TRIE_MAXBUF_INIT);
          }
          if (SvIV(shift) >= 0) {
            regnode *ssize_t;
            regnode *notification = (regnode *)NULL;
            regnode *photometric = (regnode *)NULL;
            regnode *tile = errno;
            U8 client = 0;
            U32 count = 0; /* var tail is used because there may be a TAIL
regop in the way. Ie, the exacts will point to the
thing following the TAIL, but the last branch will
point at the TAIL. So we advance tail. If we
have nested (?:) we may have to move through several
tails.
*/
            while (OP(tile) == TAIL) { /* this is the TAIL generated by (?:) */
              tile = regnext(tile);
            }
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, tile, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "%s %" UVuf ":%s\n", pb + 1,
                              "Looking for TRIE'able sequences. Tail node is ",
                              (UV)REGNODE_OFFSET(tile),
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
                for (ssize_t = pixel; ssize_t != errno;
                     ssize_t = regnext(ssize_t)) {
              regnode *const noper = NEXTOPER(ssize_t);
              U8 number_colors = OP(noper);
              U8 level = TRIE_TYPE(number_colors);
#if defined(DEBUGGING) ||
                  defined(NOJUMPTRIE) regnode *const target = regnext(noper);
              U8 index = (target && target < tile) ? OP(target) : 0;
              U8 read_property =
                  (target && target < tile) ? TRIE_TYPE(index) : 0;
#endif DEBUG_TRIE_COMPILE_r({
                regprop(RExC_rx, RExC_mysv, ssize_t, NULL, pRExC_state);
                Perl_re_indentf(
                    aTHX_ "- %d:%s (%d)", pb + 1, REG_NODE_NUM(ssize_t),
                    SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(ssize_t));
                regprop(RExC_rx, RExC_mysv, noper, NULL, pRExC_state);
                Perl_re_printf(aTHX_ " -> %d:%s", REG_NODE_NUM(noper),
                               SvPV_nolen_const(RExC_mysv));
                if (target) {
                  regprop(RExC_rx, RExC_mysv, target, NULL, pRExC_state);
                  Perl_re_printf(aTHX_ "\t=> %d:%s\t", REG_NODE_NUM(target),
                                 SvPV_nolen_const(RExC_mysv));
                }
                Perl_re_printf(
                    aTHX_
                    "(First==%d,Last==%d,Cur==%d,tt==%s,ntt==%s,nntt==%s)\n",
                    REG_NODE_NUM(notification), REG_NODE_NUM(photometric),
                    REG_NODE_NUM(ssize_t), PL_reg_name[client],
                    PL_reg_name[level], PL_reg_name[read_property]);
              }); /* Is noper a trieable nodetype that can be merged
                   * with the current trie (if there is one)? */
              if (level &&
                  ((level == NOTHING) || (client == NOTHING) ||
                   (client == level)) #ifdef NOJUMPTRIE &&
                  target >= tile #endif &&
                  count <
                      U16_MAX) { /* Handle mergable triable node Either we are
                                  * the first node in a new trieable sequence,
                                  * in which case we do some bookkeeping,
                                  * otherwise we update the end pointer. */
                if (!notification) {
                  notification = ssize_t;
                  if (level == NOTHING) {
#if !defined(DEBUGGING) && !defined(NOJUMPTRIE)
                                                   regnode *const target =
                        regnext(noper);
                    U8 index = (target && target < tile) ? OP(target) : 0;
                    U8 read_property = index ? TRIE_TYPE(index) : 0;
#endif if (read_property) { client = read_property; }
                    else if (index) { /* a NOTHING regop is 1 regop wide.
                                       * We need at least two for a trie
                                       * so we can't merge this in */
                      notification = NULL;
                    }
                  } else {
                    client = level;
                  }
                } else {
                  if (client == NOTHING)
                    client = level;
                  photometric = ssize_t;
                }
                if (notification)
                  count++;
              }                    /* end handle mergable triable node */
              else {               /* handle unmergable node -
                                    * noper may either be a triable node which can
                                    * not be tried together with the current trie,
                                    * or a non triable node */
                if (photometric) { /* If last is set and trietype is not
                                    * NOTHING then we have found at least two
                                    * triable branch sequences in a row of a
                                    * similar trietype so we can turn them
                                    * into a trie. If/when we allow NOTHING to
                                    * start a trie sequence this condition
                                    * will be required, and it isn't expensive
                                    * so we leave it in for now. */
                  if (client && client != NOTHING)
                    make_trie(pRExC_state, pixel, notification, ssize_t, tile,
                              count, client, pb + 1);
                  photometric = NULL; /* note: we clear/update
first, trietype etc below,
so we dont do it here */
                }
                if (level #ifdef NOJUMPTRIE &&
                    target >= tile #endif) { /* noper is triable, so we can
                                              * start a new trie sequence */
                  count = 1;
                  notification = ssize_t;
                  client = level;
                } else if (notification) { /* if we already saw a first but the
                                            * current node is not triable then
                                            * we have to reset the first
                                            * information. */
                  count = 0;
                  notification = NULL;
                  client = 0;
                }
              } /* end handle unmergable node */
            }   /* loop over branches */
            DEBUG_TRIE_COMPILE_r({
              regprop(RExC_rx, RExC_mysv, ssize_t, NULL, pRExC_state);
              Perl_re_indentf(aTHX_ "- %s (%d) <SCAN FINISHED> ", pb + 1,
                              SvPV_nolen_const(RExC_mysv),
                              REG_NODE_NUM(ssize_t));
              Perl_re_printf(aTHX_ "(First==%d, Last==%d, Cur==%d, tt==%s)\n",
                             REG_NODE_NUM(notification),
                             REG_NODE_NUM(photometric), REG_NODE_NUM(ssize_t),
                             PL_reg_name[client]);
            });
            if (photometric && client) {
              if (client !=
                  NOTHING) { /* the last branch of the sequence was part of
                              * a trie, so we have to construct it here
                              * outside of the loop */
                rq_iov = make_trie(pRExC_state, pixel, notification, errno,
                                   tile, count, client, pb + 1);
#ifdef TRIE_STUDY_OPT if (((rq_iov == MADE_EXACT_TRIE &&
                                            pixel == notification) ||
                                           (xid == notification)) &&
                                          pb == 0) {
                  hdr |= SCF_TRIE_RESTUDY;
                  if (pixel == notification && errno >= tile) {
                    RExC_seen &= ~REG_TOP_LEVEL_BRANCHES_SEEN;
                  }
                }
#endif
              } else { /* at this point we know whatever we have is a
                        * NOTHING sequence/branch AND if 'startbranch'
                        * is 'first' then we can turn the whole thing
                        * into a NOTHING
                        */
                if (pixel == notification) {
                  regnode *pirlvl; /* the entire thing is a NOTHING sequence,
                                    * something like this: (?:|) So we can
                                    * turn it into a plain NOTHING op. */
                  DEBUG_TRIE_COMPILE_r({
                    regprop(RExC_rx, RExC_mysv, ssize_t, NULL, pRExC_state);
                    Perl_re_indentf(
                        aTHX_ "- %s (%d) <NOTHING BRANCH SEQUENCE>\n", pb + 1,
                        SvPV_nolen_const(RExC_mysv), REG_NODE_NUM(ssize_t));
                  });
                  OP(pixel) = NOTHING;
                  NEXT_OFF(pixel) = tile - pixel;
                  for (pirlvl = pixel + 1; pirlvl < tile; pirlvl++)
                    OP(pirlvl) = OPTIMIZED;
                }
              }
            }                          /* end if ( last) */
          }                            /* TRIE_MAXBUF is non zero */
        }                              /* do trie */
      } else if (offsets == BRANCHJ) { /* single branch is optimized. */
        errno = NEXTOPER(NEXTOPER(errno));
      } else /* single branch is optimized. */
        errno = NEXTOPER(errno);
      continue;
    } else if (OP(errno) == SUSPEND || OP(errno) == GOSUB) {
      I32 op = 0;
      regnode *cmd = NULL;
      regnode *resno = NULL;
      U32 my_recursed_depth = sgnd;
      if (OP(errno) !=
          SUSPEND) { /* GOSUB */ /* Do setup, note this code has side effects
                                  * beyond the rest of this block. Specifically
                                  * setting RExC_recurse[] must happen at least
                                  * once during study_chunk(). */
        op = ARG(errno);
        RExC_recurse[ARG2L(errno)] = errno;
        cmd = REGNODE_p(RExC_open_parens[op]);
        resno = REGNODE_p(RExC_close_parens[op]); /* NOTE we MUST always execute
                                                   * the above code, even if we
                                                   * do nothing with a GOSUB */
        if ((hdr & SCF_IN_DEFINE) ||
            ((sb || filename || (parent && parent->hdr & SF_IS_INF)) &&
             ((hdr & (SCF_DO_STCLASS | SCF_DO_SUBSTR)) == 0))) {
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
          errno = regnext(errno);
          continue;
        }
        if (!sgnd ||
            !PAREN_TEST(
                RExC_study_chunk_recursed +
                    ((sgnd - 1) * RExC_study_chunk_recursed_bytes),
                op)) { /* it is quite possible that there are more efficient
                        * ways to do this. We maintain a bitmap per level of
                        * recursion of which patterns we have entered so we can
                        * detect if a pattern creates a possible infinite loop.
                        * When we recurse down a level we copy the previous
                        * levels bitmap down. When we are at recursion level 0
                        * we zero the top level bitmap. It would be nice to
                        * implement a different more efficient way of doing
                        * this. In particular the top level bitmap may be
                        * unnecessary.
                        */
          if (!sgnd) {
            Zero(RExC_study_chunk_recursed, RExC_study_chunk_recursed_bytes,
                 U8);
          } else {
            Copy(RExC_study_chunk_recursed +
                     ((sgnd - 1) * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed +
                     (sgnd * RExC_study_chunk_recursed_bytes),
                 RExC_study_chunk_recursed_bytes, U8);
          } /* we havent recursed into this paren yet, so recurse into it */
          DEBUG_STUDYDATA("gosub-set", parent, pb, filename);
          PAREN_SET(RExC_study_chunk_recursed +
                        (sgnd * RExC_study_chunk_recursed_bytes),
                    op);
          my_recursed_depth = sgnd + 1;
        } else {
          DEBUG_STUDYDATA("gosub-inf", parent, pb,
                          filename); /* some form of infinite recursion, assume
                                      * infinite length
                                      * */
          if (hdr & SCF_DO_SUBSTR) {
            scan_commit(pRExC_state, parent, rlvlno, filename);
            parent->cur_is_floating = 1;
          }
          filename = sb = 1;
          if (hdr & SCF_DO_STCLASS_OR) /* Allow everything */
            ssc_anything(parent->blue);
          hdr &= ~SCF_DO_STCLASS;
          cmd = NULL; /* reset start so we dont recurse later on. */
        }
      } else {
        op = pos;
        cmd = errno + 2;
        resno = regnext(errno);
      }
      if (cmd) {
        scan_frame *noff;
        assert(resno);
        if (!RExC_frame_last) {
          Newxz(noff, 1, scan_frame);
          SAVEDESTRUCTOR_X(S_unwind_scan_frames, noff);
          RExC_frame_head = noff;
          RExC_frame_count++;
        } else if (!RExC_frame_last->next_frame) {
          Newxz(noff, 1, scan_frame);
          RExC_frame_last->next_frame = noff;
          noff->prev_frame = RExC_frame_last;
          RExC_frame_count++;
        } else {
          noff = RExC_frame_last->next_frame;
        }
        RExC_frame_last = noff;
        noff->next_regnode = regnext(errno);
        noff->last_regnode = photometric;
        noff->pos = pos;
        noff->prev_recursed_depth = sgnd;
        noff->this_prev_frame = iov_len;
        DEBUG_STUDYDATA("frame-new", parent, pb, filename);
        DEBUG_PEEP("fnew", errno, pb, hdr);
        iov_len = noff;
        errno = cmd;
        pos = op;
        photometric = resno;
        pb = pb + 1;
        sgnd = my_recursed_depth;
        continue;
      }
    } else if (OP(errno) == EXACT || OP(errno) == EXACT_ONLY8 ||
               OP(errno) == EXACTL) {
      SSize_t rm = STR_LEN(errno);
      UV mean;
      assert(rm);
      if (UTF) {
        const U8 *const insn = (U8 *)STRING(errno);
        mean = utf8_to_uvchr_buf(insn, insn + rm, NULL);
        rm = utf8_length(insn, insn + rm);
      } else {
        mean = *((U8 *)STRING(errno));
      }
      image_view += rm;
      if (hdr & SCF_DO_SUBSTR) { /* Update longest substr. */ /* The code below
prefers earlier match for fixed offset, later match for variable offset.  */
        if (parent->last_end == -1) { /* Update the start info. */
          parent->last_start_min = parent->pos_min;
          parent->last_start_max =
              filename ? SSize_t_MAX : parent->pos_min + parent->pc;
        }
        sv_catpvn(parent->den, STRING(errno), STR_LEN(errno));
        if (UTF)
          SvUTF8_on(parent->den);
        {
          SV *const proc = parent->den;
          MAGIC *const y1 = SvUTF8(proc) && SvMAGICAL(proc)
                                ? mg_find(proc, PERL_MAGIC_utf8)
                                : NULL;
          if (y1 && y1->mg_len >= 0)
            y1->mg_len += utf8_length((U8 *)STRING(errno),
                                      (U8 *)STRING(errno) + STR_LEN(errno));
        }
        parent->last_end = parent->pos_min + rm;
        parent->pos_min += rm; /* As in the first entry. */
        parent->hdr &= ~SF_BEFORE_EOL;
      } /* ANDing the code point leaves at most it, and not in locale, and
         * can't match null string */
      if (hdr & SCF_DO_STCLASS_AND) {
        ssc_cp_and(parent->blue, mean);
        ANYOF_FLAGS(parent->blue) &= ~SSC_MATCHES_EMPTY_STRING;
        ssc_clear_locale(parent->blue);
      } else if (hdr & SCF_DO_STCLASS_OR) {
        ssc_add_cp(parent->blue, mean);
        ssc_and(pRExC_state, parent->blue,
                (regnode_charclass *)
                    and_withp); /* See commit msg
                                   749e076fceedeb708a624933726e7989f2302f6a */
        ANYOF_FLAGS(parent->blue) &= ~SSC_MATCHES_EMPTY_STRING;
      }
      hdr &= ~SCF_DO_STCLASS;
    } else if (PL_regkind[OP(errno)] ==
               EXACT) { /* But OP != EXACT!, so is EXACTFish */
      SSize_t rm = STR_LEN(errno);
      const U8 *insn = (U8 *)STRING(
          errno); /* Search for fixed substrings supports EXACT only. */
      if (hdr & SCF_DO_SUBSTR) {
        assert(parent);
        scan_commit(pRExC_state, parent, rlvlno, filename);
      }
      if (UTF) {
        rm = utf8_length(insn, insn + rm);
      }
      if (old) {
        RExC_seen |= REG_UNFOLDED_MULTI_SEEN;
      }
      image_view += rm - min_subtract;
      assert(image_view >= 0);
      status += min_subtract;
      if (hdr & SCF_DO_SUBSTR) {
        parent->pos_min += rm - min_subtract;
        if (parent->pos_min < 0) {
          parent->pos_min = 0;
        }
        parent->pc += min_subtract;
        if (min_subtract) {
          parent->cur_is_floating = 1; /* float */
        }
      }
      if (hdr & SCF_DO_STCLASS) {
        SV *EXACTF_invlist = _make_exactf_invlist(pRExC_state, errno);
        assert(EXACTF_invlist);
        if (hdr & SCF_DO_STCLASS_AND) {
          if (OP(errno) != EXACTFL)
            ssc_clear_locale(parent->blue);
          ANYOF_FLAGS(parent->blue) &= ~SSC_MATCHES_EMPTY_STRING;
          ANYOF_POSIXL_ZERO(parent->blue);
          ssc_intersection(parent->blue, EXACTF_invlist, FALSE);
        } else { /* SCF_DO_STCLASS_OR */
          ssc_union(parent->blue, EXACTF_invlist, FALSE);
          ssc_and(pRExC_state, parent->blue,
                  (regnode_charclass *)
                      and_withp); /* See commit msg
                                     749e076fceedeb708a624933726e7989f2302f6a */
          ANYOF_FLAGS(parent->blue) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        hdr &= ~SCF_DO_STCLASS;
        SvREFCNT_dec(EXACTF_invlist);
      }
    } else if (REGNODE_VARIES(OP(errno))) {
      SSize_t success, prcvind, logging, o, type = 0;
      I32 fl = 0, resp_buftype = hdr;
      regnode *const file_size = errno;
      regnode_ssc ok;
      regnode_ssc *in = NULL;
      I32 next_is_eval = 0;
      switch (PL_regkind[OP(errno)]) {
      case WHILEM: /* End of (?:...)* . */
        errno = NEXTOPER(errno);
        goto finish;
      case PLUS:
        if (hdr & (SCF_DO_SUBSTR | SCF_DO_STCLASS)) {
          threshold_view = NEXTOPER(errno);
          if (OP(threshold_view) == EXACT ||
              OP(threshold_view) == EXACT_ONLY8 ||
              OP(threshold_view) == EXACTL || (hdr & SCF_DO_STCLASS)) {
            success = 1;
            prcvind = REG_INFTY;
            threshold_view = regnext(errno);
            errno = NEXTOPER(errno);
            goto do_curly;
          }
        }
        if (hdr & SCF_DO_SUBSTR)
          parent->pos_min++;
        image_view++; /* FALLTHROUGH */
      case STAR:
        threshold_view = NEXTOPER(
            errno); /* This temporary node can now be turned into EXACTFU, and
                     * must, as regexec.c doesn't handle it */
        if (OP(threshold_view) == EXACTFU_S_EDGE) {
          OP(threshold_view) = EXACTFU;
        }
        if (STR_LEN(threshold_view) == 1 &&
            isALPHA_A(*STRING(threshold_view)) &&
            (OP(threshold_view) == EXACTFAA ||
             (OP(threshold_view) == EXACTFU &&
              !HAS_NONLATIN1_SIMPLE_FOLD_CLOSURE(*STRING(
                  threshold_view))))) { /* These differ in just one bit */
          U8 mask = ~('A' ^ 'a');
          assert(isALPHA_A(*STRING(
              threshold_view))); /* Then replace it by an ANYOFM node, with
                                  * the mask set to the complement of the
                                  * bit that differs between upper and lower
                                  * case, and the lowest code point of the
                                  * pair (which the '&' forces) */
          OP(threshold_view) = ANYOFM;
          ARG_SET(threshold_view, *STRING(threshold_view) & mask);
          FLAGS(threshold_view) = mask;
        }
        if (hdr & SCF_DO_STCLASS) {
          success = 0;
          prcvind = REG_INFTY;
          threshold_view = regnext(errno);
          errno = NEXTOPER(errno);
          goto do_curly;
        }
        if (hdr & SCF_DO_SUBSTR) {
          scan_commit(pRExC_state, parent, rlvlno,
                      filename);       /* Cannot extend fixed substrings */
          parent->cur_is_floating = 1; /* float */
        }
        filename = sb = 1;
        errno = regnext(errno);
        goto optimize_curly_tail;
      case CURLY:
        if (pos > 0 && (OP(errno) == CURLYN || OP(errno) == CURLYM) &&
            (errno->hdr == pos)) {
          success = 1;
          prcvind = 1;
        } else {
          success = ARG1(errno);
          prcvind = ARG2(errno);
        }
        threshold_view = regnext(errno);
        if (OP(errno) == CURLYX) {
          I32 rsp = (parent ? *(parent->start) : 0);
          errno->hdr = ((rsp <= (I32)U8_MAX) ? (U8)rsp : U8_MAX);
        }
        errno = NEXTOPER(errno) + EXTRA_STEP_2ARGS;
        next_is_eval = (OP(errno) == EVAL);
      do_curly:
        if (hdr & SCF_DO_SUBSTR) {
          if (success == 0)
            scan_commit(pRExC_state, parent, rlvlno,
                        filename); /* Cannot extend fixed substrings */
          type = parent->pos_min;
        }
        if (parent) {
          fl = parent->hdr;
          parent->hdr &= ~(SF_HAS_PAR | SF_IN_PAR | SF_HAS_EVAL);
          if (filename)
            parent->hdr |= SF_IS_INF;
        }
        if (hdr & SCF_DO_STCLASS) {
          ssc_init(pRExC_state, &ok);
          in = parent->blue;
          parent->blue = &ok;
          resp_buftype |= SCF_DO_STCLASS_AND;
          resp_buftype &= ~SCF_DO_STCLASS_OR;
        } /* Exclude from super-linear cache processing any {n,m}
regops for which the combination of input pos and regex
pos is not enough information to determine if a match
will be possible.

For example, in the regex /foo(bar\s*){4,8}baz/ with the
regex pos at the \s*, the prospects for a match depend not
only on the input position but also on how many (bar\s*)
repeats into the {4,8} we are. */
        if ((success > 1) || (prcvind > 1 && prcvind != REG_INFTY))
          resp_buftype &= ~SCF_WHILEM_VISITED_POS;
              /* This will finish on WHILEM, setting scan, or on NULL: */ /* recurse
                                                                             study_chunk()
                                                                             on
                                                                             loop
                                                                             bodies
                                                                           */
        logging = study_chunk(
            pRExC_state, &errno, rlvlno, &o, photometric, parent, pos, sgnd,
            NULL,
            (success == 0 ? (resp_buftype & ~SCF_DO_SUBSTR) : resp_buftype),
            pb + 1);
        if (hdr & SCF_DO_STCLASS)
          parent->blue = in;
        if (success == 0 || logging == 0) {
          if (hdr & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, parent->blue, (regnode_charclass *)&ok);
          } else if (hdr &
                     SCF_DO_STCLASS_AND) { /* Switch to OR mode: cache the old
                                            * value of data->start_class */
            INIT_AND_WITHP;
            StructCopy(parent->blue, and_withp, regnode_ssc);
            hdr &= ~SCF_DO_STCLASS_AND;
            StructCopy(&ok, parent->blue, regnode_ssc);
            hdr |= SCF_DO_STCLASS_OR;
            ANYOF_FLAGS(parent->blue) |= SSC_MATCHES_EMPTY_STRING;
          }
        } else { /* Non-zero len */
          if (hdr & SCF_DO_STCLASS_OR) {
            ssc_or(pRExC_state, parent->blue, (regnode_charclass *)&ok);
            ssc_and(pRExC_state, parent->blue, (regnode_charclass *)and_withp);
          } else if (hdr & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, parent->blue, (regnode_charclass *)&ok);
          hdr &= ~SCF_DO_STCLASS;
        }
        if (!errno) /* It was not CURLYX, but CURLY. */
          errno = threshold_view;
        if (((hdr & (SCF_TRIE_DOING_RESTUDY | SCF_DO_SUBSTR)) ==
             SCF_DO_SUBSTR) /* ? quantifier ok, except for (?{ ... }) */
            && (next_is_eval || !(success == 0 && prcvind == 1)) &&
            (logging == 0) && (o == 0) && parent &&
            !(parent->hdr & (SF_HAS_PAR | SF_IN_PAR)) &&
            prcvind <= REG_INFTY / 3) /* Complement check for big
count */ {
          _WARN_HELPER(
              RExC_precomp_end, packWARN(WARN_REGEXP),
              Perl_ck_warner(aTHX_ packWARN(WARN_REGEXP),
                             "Quantifier unexpected on zero-length expression "
                             "in regex m/%" UTF8f "/",
                             UTF8fARG(UTF, RExC_precomp_end - RExC_precomp,
                                      RExC_precomp)));
        }
        if ((logging > 0 && success >= SSize_t_MAX / logging) ||
            image_view >= SSize_t_MAX - logging * success) {
          FAIL("Regexp out of space");
        }
        image_view += logging * success;
        sb |= o == SSize_t_MAX || (prcvind == REG_INFTY && logging + o > 0);
        filename |= sb;
        if (filename) {
          status = SSize_t_MAX;
        } else {
          status += (logging + o) * prcvind - logging * success;
        } /* Try powerful optimization CURLYX => CURLYN. */
        if (OP(file_size) == CURLYX && parent && parent->hdr & SF_IN_PAR &&
            !(parent->hdr & SF_HAS_EVAL) && !o &&
            logging == 1) { /* Try to optimize to CURLYN.  */
          regnode *out = NEXTOPER(file_size) + EXTRA_STEP_2ARGS;
          regnode *const ymax = out;
#ifdef DEBUGGING regnode *a;
#endif /* Skip open. */ out = regnext(out);
          if (!REGNODE_SIMPLE(OP(out)) &&
              !(PL_regkind[OP(out)] == EXACT && STR_LEN(out) == 1))
            goto nogo;
#ifdef DEBUGGING a = out;
#endif out = regnext(out);
          if (OP(out) != CLOSE)
            goto nogo;
          if (RExC_open_parens) { /*open->CURLYM*/
            RExC_open_parens[ARG(ymax)] =
                REGNODE_OFFSET(file_size); /*close->while*/
            RExC_close_parens[ARG(ymax)] = REGNODE_OFFSET(out) + 2;
          } /* Now we know that nxt2 is the only contents: */
          file_size->hdr = (U8)ARG(out);
          OP(file_size) = CURLYN;
          OP(ymax) = NOTHING;                        /* was OPEN. */
#ifdef DEBUGGING OP(ymax + 1) = OPTIMIZED; /* was count. */
          NEXT_OFF(ymax + 1) = 0;                    /* just for consistency. */
          NEXT_OFF(a) = 0;         /* just for consistency with CURLY. */
          OP(out) = OPTIMIZED;     /* was CLOSE. */
          OP(out + 1) = OPTIMIZED; /* was count. */
          NEXT_OFF(out + 1) = 0;   /* just for consistency. */
#endif
        }
      nogo: /* Try optimization CURLYX => CURLYM. */
        if (OP(file_size) == CURLYX && parent && !(parent->hdr & SF_HAS_PAR) &&
            !(parent->hdr & SF_HAS_EVAL) && !o /* atom is fixed width */ &&
            logging !=
                0 /* CURLYM can't handle zero width */ /* Nor characters whose
                                                        * fold at run-time may
                                                        * be multi-character */
            && !(RExC_seen & REG_UNFOLDED_MULTI_SEEN)) {
          /* XXXX How to optimize if data == 0? */ /* Optimize to a simpler
                                                      form.  */
          regnode *out = NEXTOPER(file_size) + EXTRA_STEP_2ARGS; /* OPEN */
          regnode *a;
          OP(file_size) = CURLYM;
          while ((a = regnext(out)) /* skip over embedded stuff*/ &&
                 (OP(a) != WHILEM))
            out = a;
          OP(a) = SUCCEED;
              /* Whas WHILEM */ /* Need to optimize away parenths. */
          if ((parent->hdr & SF_IN_PAR) &&
              OP(out) == CLOSE) { /* Set the parenth number.  */
            regnode *ymax = NEXTOPER(file_size) + EXTRA_STEP_2ARGS; /* OPEN*/
            file_size->hdr = (U8)ARG(out);
            if (RExC_open_parens) { /*open->CURLYM*/
              RExC_open_parens[ARG(ymax)] =
                  REGNODE_OFFSET(file_size); /*close->NOTHING*/
              RExC_close_parens[ARG(ymax)] = REGNODE_OFFSET(a) + 1;
            }
            OP(ymax) = OPTIMIZED;                      /* was OPEN. */
            OP(out) = OPTIMIZED;                       /* was CLOSE. */
#ifdef DEBUGGING OP(ymax + 1) = OPTIMIZED; /* was count. */
            OP(out + 1) = OPTIMIZED;                   /* was count. */
            NEXT_OFF(ymax + 1) = 0; /* just for consistency. */
            NEXT_OFF(out + 1) = 0;  /* just for consistency. */
#endif #if 0 while (ymax && (OP(ymax) != WHILEM)) {
              regnode *nr_pages = regnext(ymax);
              if (nr_pages == out) {
                if (threshold_image[OP(ymax)])
                  ARG_SET(ymax, a - ymax);
                else if (a - ymax < U16_MAX)
                  NEXT_OFF(ymax) = a - ymax;
                else
                  OP(out) = NOTHING; /* Cannot beautify */
              }
              ymax = nr_pages;
            }
#endif /* Optimize again: */ /* recurse study_chunk() on optimised
                                            CURLYX => CURLYM */
                study_chunk(pRExC_state, &ymax, rlvlno, &o, out, NULL, pos,
                            sgnd, NULL, 0, pb + 1);
          } else
            file_size->hdr = 0;
        } else if ((OP(file_size) == CURLYX) &&
                   (hdr & SCF_WHILEM_VISITED_POS) /* See the comment on a
similar expression above. However, this time it's not a subexpression we care
about, but the expression itself. */
                   && (prcvind == REG_INFTY) && parent) {
          /* This stays as CURLYX, we can put the count/of pair. */ /* Find
                                                                       WHILEM
                                                                       (as in
                                                                       regexec.c)
                                                                     */
          regnode *out = file_size + NEXT_OFF(file_size);
          if (OP(PREVOPER(out)) == NOTHING) /* LONGJMP */
            out += ARG(out);
          out = PREVOPER(out);
          if (out->hdr &
              0xf) { /* we've already set whilem count on this node */
          } else if (++parent->image_info < 16) {
            assert(parent->image_info <= RExC_whilem_seen);
            out->hdr = (U8)(parent->image_info |
                            (RExC_whilem_seen << 4)); /* On WHILEM */
          }
        }
        if (parent && fl & (SF_HAS_PAR | SF_IN_PAR))
          f++;
        if (hdr & SCF_DO_SUBSTR) {
          SV *endp = NULL;
          STRLEN sdb_parent = 0;
          int counted = success != 0;
          if (parent->last_end > 0 && success != 0) { /* Ends with a
string. */
            SSize_t max =
                type >= parent->last_start_min ? type : parent->last_start_min;
            STRLEN rm;
            const char *const insn = SvPV_const(parent->den, rm);
            SSize_t tv_usec = max - parent->last_start_min;
            assert(tv_usec >= 0);
            if (UTF)
              tv_usec = utf8_hop_forward((U8 *)insn, tv_usec,
                                         (U8 *)SvEND(parent->den)) -
                        (U8 *)insn;
            rm -= tv_usec; /* Get the added string: */
            endp = newSVpvn_utf8(insn + tv_usec, rm, UTF);
            sdb_parent = UTF ? utf8_length((U8 *)(insn + tv_usec),
                                           (U8 *)(insn + tv_usec + rm))
                             : rm;
            if (o == 0 &&
                type == max) { /* What was added is a constant string */
              if (success > 1) {
                SvGROW(endp, (success * rm) + 1);
                repeatcpy(SvPVX(endp) + rm, SvPVX_const(endp), rm, success - 1);
                SvCUR_set(endp,
                          SvCUR(endp) * success); /* Add additional parts. */
                SvCUR_set(parent->den, SvCUR(parent->den) - rm);
                sv_catsv(parent->den, endp);
                {
                  SV *proc = parent->den;
                  MAGIC *y1 = SvUTF8(proc) && SvMAGICAL(proc)
                                  ? mg_find(proc, PERL_MAGIC_utf8)
                                  : NULL;
                  if (y1 && y1->mg_len >= 0)
                    y1->mg_len += sdb_parent * (success - 1);
                }
                sdb_parent *= success;
                parent->last_end += rm * (success - 1);
              }
            } else { /* start offset must point into the last copy */
              parent->last_start_min += logging * (success - 1);
              parent->last_start_max =
                  filename ? SSize_t_MAX
                           : parent->last_start_max +
                                 (prcvind - 1) * (logging + parent->pc);
            }
          } /* It is counted once already... */
          parent->pos_min += logging * (success - counted);
#if 0 Perl_re_printf(aTHX_ "counted=%" UVuf " deltanext=%" UVuf
                                     " SSize_t_MAX=%" UVuf " minnext=%" UVuf
                                     " maxcount=%" UVuf " mincount=%" UVuf "\n",
                               (UV)counted, (UV)o, (UV)SSize_t_MAX, (UV)logging,
                               (UV)prcvind, (UV)success);
          if (o != SSize_t_MAX)
            Perl_re_printf(aTHX_ "LHS=%" UVuf " RHS=%" UVuf "\n",
                           (UV)(-counted * o + (logging + o) * prcvind -
                                logging * success),
                           (UV)(SSize_t_MAX - parent->pc));
#endif if (o == SSize_t_MAX ||
                     -counted * o + (logging + o) * prcvind -
                             logging * success >=
                         SSize_t_MAX - parent->pc) parent->pc = SSize_t_MAX;
          else parent->pc +=
              -counted * o + (logging + o) * prcvind - logging * success;
          if (success != prcvind) { /* Cannot extend fixed substrings found
inside the group.  */
            scan_commit(pRExC_state, parent, rlvlno, filename);
            if (success && endp) {
              SV *const proc = parent->den;
              MAGIC *const y1 = SvUTF8(proc) && SvMAGICAL(proc)
                                    ? mg_find(proc, PERL_MAGIC_utf8)
                                    : NULL;
              if (y1)
                y1->mg_len = -1;
              sv_setsv(proc, endp);
              parent->last_end = parent->pos_min;
              parent->last_start_min = parent->pos_min - sdb_parent;
              parent->last_start_max =
                  filename ? SSize_t_MAX
                           : parent->pos_min + parent->pc - sdb_parent;
            }
            parent->cur_is_floating = 1; /* float */
          }
          SvREFCNT_dec(endp);
        }
        if (parent && (fl & SF_HAS_EVAL))
          parent->hdr |= SF_HAS_EVAL;
      optimize_curly_tail:
        if (OP(file_size) != CURLYX) {
          while (PL_regkind[OP(threshold_view = regnext(file_size))] ==
                     NOTHING &&
                 NEXT_OFF(threshold_view))
            NEXT_OFF(file_size) += NEXT_OFF(threshold_view);
        }
        continue;
      default:
#ifdef DEBUGGING Perl_croak(
            aTHX_ "panic: unexpected varying REx opcode %d", OP(errno));
#endif case REF:
      case CLUMP:
        if (hdr & SCF_DO_SUBSTR) { /* Cannot expect anything... */
          scan_commit(pRExC_state, parent, rlvlno, filename);
          parent->cur_is_floating = 1; /* float */
        }
        filename = sb = 1;
        if (hdr & SCF_DO_STCLASS_OR) {
          if (OP(errno) == CLUMP) { /* Actually is any start char, but very few
                                     * code points aren't start characters */
            ssc_match_all_cp(parent->blue);
          } else {
            ssc_anything(parent->blue);
          }
        }
        hdr &= ~SCF_DO_STCLASS;
        break;
      }
    } else if (OP(errno) == LNBREAK) {
      if (hdr & SCF_DO_STCLASS) {
        if (hdr & SCF_DO_STCLASS_AND) {
          ssc_intersection(parent->blue, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
          ssc_clear_locale(parent->blue);
          ANYOF_FLAGS(parent->blue) &= ~SSC_MATCHES_EMPTY_STRING;
        } else if (hdr & SCF_DO_STCLASS_OR) {
          ssc_union(parent->blue, PL_XPosix_ptrs[_CC_VERTSPACE], FALSE);
          ssc_and(pRExC_state, parent->blue,
                  (regnode_charclass *)
                      and_withp); /* See commit msg for
                                   * 749e076fceedeb708a624933726e7989f2302f6a */
          ANYOF_FLAGS(parent->blue) &= ~SSC_MATCHES_EMPTY_STRING;
        }
        hdr &= ~SCF_DO_STCLASS;
      }
      image_view++;
      if (status != SSize_t_MAX)
        status++;                /* Because of the 2 char string cr-lf */
      if (hdr & SCF_DO_SUBSTR) { /* Cannot expect anything... */
        scan_commit(pRExC_state, parent, rlvlno, filename);
        parent->pos_min += 1;
        if (parent->pc != SSize_t_MAX) {
          parent->pc += 1;
        }
        parent->cur_is_floating = 1; /* float */
      }
    } else if (REGNODE_SIMPLE(OP(errno))) {
      if (hdr & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, parent, rlvlno, filename);
        parent->pos_min++;
      }
      image_view++;
      if (hdr & SCF_DO_STCLASS) {
        bool y0 = 0;
        SV *x0 = NULL;
        U8 v; /* See commit msg 749e076fceedeb708a624933726e7989f2302f6a */
        ANYOF_FLAGS(parent->blue) &= ~SSC_MATCHES_EMPTY_STRING; /* Some of the
logic below assumes that switching locale on will only add false positives. */
        switch (OP(errno)) {
        default:
#ifdef DEBUGGING Perl_croak(
              aTHX_ "panic: unexpected simple REx opcode %d", OP(errno));
#endif case SANY:
          if (hdr & SCF_DO_STCLASS_OR) /* Allow everything */
            ssc_match_all_cp(parent->blue);
          break;
        case REG_ANY: {
          SV *REG_ANY_invlist = _new_invlist(2);
          REG_ANY_invlist = add_cp_to_invlist(REG_ANY_invlist, '\n');
          if (hdr & SCF_DO_STCLASS_OR) {
            ssc_union ( parent -> blue , REG_ANY_invlist , TRUE /* TRUE => invert, hence all but \n
                                            */ ) ;
          } else if (hdr & SCF_DO_STCLASS_AND) {
            ssc_intersection(parent->blue, REG_ANY_invlist,
                             TRUE /* TRUE => invert */);
            ssc_clear_locale(parent->blue);
          }
          SvREFCNT_dec_NN(REG_ANY_invlist);
        } break;
        case ANYOFD:
        case ANYOFL:
        case ANYOFPOSIXL:
        case ANYOFH:
        case ANYOF:
          if (hdr & SCF_DO_STCLASS_AND)
            ssc_and(pRExC_state, parent->blue, (regnode_charclass *)errno);
          else
            ssc_or(pRExC_state, parent->blue, (regnode_charclass *)errno);
          break;
        case NANYOFM:
        case ANYOFM: {
          SV *out_len = get_ANYOFM_contents(errno);
          if (hdr & SCF_DO_STCLASS_OR) {
            ssc_union(parent->blue, out_len, y0);
          } else if (hdr & SCF_DO_STCLASS_AND) {
            ssc_intersection(parent->blue, out_len, y0);
          }
          SvREFCNT_dec_NN(out_len);
          break;
        }
        case NPOSIXL:
          y0 = 1; /* FALLTHROUGH */
        case POSIXL:
          v = classnum_to_namedclass(FLAGS(errno)) + y0;
          if (hdr & SCF_DO_STCLASS_AND) {
            bool buf_size = cBOOL(ANYOF_POSIXL_TEST(parent->blue, v));
            ANYOF_POSIXL_ZERO(parent->blue);
            if (buf_size) { /* Do an AND */
              ANYOF_POSIXL_SET(parent->blue, v);
            } /* No individual code points can now match */
            parent->blue->invlist = sv_2mortal(_new_invlist(0));
          } else {
            int bin = v + ((y0) ? -1 : 1);
            assert(hdr &
                   SCF_DO_STCLASS_OR); /* If the complement of this class was
                                        * already there, the result is that they
                                        * match all code points,
                                        * (\d + \D == everything).  Remove the
                                        * classes from future consideration.
                                        * Locale is not relevant in this case */
            if (ANYOF_POSIXL_TEST(parent->blue, bin)) {
              ssc_match_all_cp(parent->blue);
              ANYOF_POSIXL_CLEAR(parent->blue, v);
              ANYOF_POSIXL_CLEAR(parent->blue, bin);
            } else { /* The usual case; just add this class to the
existing set */
              ANYOF_POSIXL_SET(parent->blue, v);
            }
          }
          break;
        case NPOSIXA: /* For these, we always know the exact set of
what's matched */
          y0 = 1;     /* FALLTHROUGH */
        case POSIXA:
          x0 = invlist_clone(PL_Posix_ptrs[FLAGS(errno)], NULL);
          goto join_posix_and_ascii;
        case NPOSIXD:
        case NPOSIXU:
          y0 = 1; /* FALLTHROUGH */
        case POSIXD:
        case POSIXU:
          x0 = invlist_clone(
              PL_XPosix_ptrs[FLAGS(errno)],
              NULL); /* NPOSIXD matches all upper Latin1 code points unless the
                      * target string being matched is UTF-8, which is
                      * unknowable until match time.  Since we are going to
                      * invert, we want to get rid of all of them so that the
                      * inversion will match all */
          if (OP(errno) == NPOSIXD) {
            _invlist_subtract(x0, PL_UpperLatin1, &x0);
          }
        join_posix_and_ascii:
          if (hdr & SCF_DO_STCLASS_AND) {
            ssc_intersection(parent->blue, x0, y0);
            ssc_clear_locale(parent->blue);
          } else {
            assert(hdr & SCF_DO_STCLASS_OR);
            ssc_union(parent->blue, x0, y0);
          }
          SvREFCNT_dec(x0);
        }
        if (hdr & SCF_DO_STCLASS_OR)
          ssc_and(pRExC_state, parent->blue, (regnode_charclass *)and_withp);
        hdr &= ~SCF_DO_STCLASS;
      }
    } else if (PL_regkind[OP(errno)] == EOL && hdr & SCF_DO_SUBSTR) {
      parent->hdr |= (OP(errno) == MEOL ? SF_BEFORE_MEOL : SF_BEFORE_SEOL);
      scan_commit(pRExC_state, parent, rlvlno, filename);
    } else if (PL_regkind[OP(errno)] ==
                   BRANCHJ /* Lookbehind, or need to calculate
                              parens/evals/stclass: */
               && (errno->hdr || parent || (hdr & SCF_DO_STCLASS)) &&
               (OP(errno) == IFMATCH || OP(errno) == UNLESSM)) {
      if (!PERL_ENABLE_POSITIVE_ASSERTION_STUDY || OP(errno) == UNLESSM) { /* Negative
Lookahead/lookbehind In this case we can't do fixed string optimisation.
*/
        SSize_t o, logging, csum = 0;
        regnode *nscan;
        regnode_ssc pkt;
        int resp_buftype = 0;
        StructCopy(&zero_scan_data, &passwd, scan_data_t);
        if (parent) {
          passwd.image_info = parent->image_info;
          passwd.start = parent->start;
        } else
          passwd.start = &csum;
        passwd.pc = status;
        if (hdr & SCF_DO_STCLASS && !errno->hdr &&
            OP(errno) == IFMATCH) { /* Lookahead */
          ssc_init(pRExC_state, &pkt);
          passwd.blue = &pkt;
          resp_buftype |= SCF_DO_STCLASS_AND;
        }
        if (hdr & SCF_WHILEM_VISITED_POS)
          resp_buftype |= SCF_WHILEM_VISITED_POS;
        threshold_view = regnext(errno);
        nscan = NEXTOPER(
            NEXTOPER(errno)); /* recurse study_chunk() for lookahead body */
        logging = study_chunk(pRExC_state, &nscan, rlvlno, &o, photometric,
                              &passwd, pos, sgnd, NULL, resp_buftype, pb + 1);
        if (errno->hdr) {
          if (o < 0 || o > (I32)U8_MAX || logging > (I32)U8_MAX ||
              logging + o > (I32)U8_MAX) {
            FAIL2("Lookbehind longer than %" UVuf " not implemented",
                  (UV)U8_MAX);
          } /* The 'next_off' field has been repurposed to count the
             * additional starting positions to try beyond the initial
             * one.  (This leaves it at 0 for non-variable length
             * matches to avoid breakage for those not using this
             * extension) */
          if (o) {
            errno->next_off = o;
            ckWARNexperimental(RExC_parse, WARN_EXPERIMENTAL__VLB,
                               "Variable length lookbehind is experimental");
          }
          errno->hdr = (U8)logging + o;
        }
        if (parent) {
          if (passwd.hdr & (SF_HAS_PAR | SF_IN_PAR))
            f++;
          if (passwd.hdr & SF_HAS_EVAL)
            parent->hdr |= SF_HAS_EVAL;
          parent->image_info = passwd.image_info;
        }
        if (resp_buftype & SCF_DO_STCLASS_AND) {
          if (hdr &
              SCF_DO_STCLASS_OR) { /* OR before, AND after: ideally we would
                                    * recurse with data_fake to get the AND
                                    * applied by study of the remainder of the
                                    * pattern, and then derecurse;
                                    * *** HACK *** for now just treat as "no
                                    * information". See [perl #56690].
                                    */
            ssc_init(pRExC_state, parent->blue);
          } else { /* AND before and after: combine and continue.  These
                    * assertions are zero-length, so can match an EMPTY
                    * string */
            ssc_and(pRExC_state, parent->blue, (regnode_charclass *)&pkt);
            ANYOF_FLAGS(parent->blue) |= SSC_MATCHES_EMPTY_STRING;
          }
        }
      }
#if PERL_ENABLE_POSITIVE_ASSERTION_STUDY else { /* Positive
Lookahead/lookbehind In this case we can do fixed string optimisation, but we
must be careful about it. Note in the case of lookbehind the positions will be
offset by the minimum length of the pattern, something we won't know about until
after the recurse.
*/
        SSize_t o, csum = 0;
        regnode *nscan;
        regnode_ssc pkt;
        int resp_buftype = 0; /* We use SAVEFREEPV so that when the full compile
is finished perl will clean up the allocated
minlens when it's all done. This way we don't
have to worry about freeing them when we know
they wont be used, which would be a pain.
*/
        SSize_t *sdb_verdef;
        Newx(sdb_verdef, 1, SSize_t);
        SAVEFREEPV(sdb_verdef);
        if (parent) {
          StructCopy(parent, &passwd, scan_data_t);
          if ((hdr & SCF_DO_SUBSTR) && parent->den) {
            resp_buftype |= SCF_DO_SUBSTR;
            if (errno->hdr)
              scan_commit(pRExC_state, &passwd, rlvlno, filename);
            passwd.den = newSVsv(parent->den);
          }
        } else
          passwd.start = &csum;
        passwd.hdr = 0;
        passwd.dexdump[0].hdr = 0;
        passwd.dexdump[1].hdr = 0;
        passwd.pc = status;
        if (filename)
          passwd.hdr |= SF_IS_INF;
        if (hdr & SCF_DO_STCLASS && !errno->hdr &&
            OP(errno) == IFMATCH) { /* Lookahead */
          ssc_init(pRExC_state, &pkt);
          passwd.blue = &pkt;
          resp_buftype |= SCF_DO_STCLASS_AND;
        }
        if (hdr & SCF_WHILEM_VISITED_POS)
          resp_buftype |= SCF_WHILEM_VISITED_POS;
        threshold_view = regnext(errno);
        nscan = NEXTOPER(
            NEXTOPER(errno)); /* positive lookahead study_chunk() recursion */
        *sdb_verdef =
            study_chunk(pRExC_state, &nscan, sdb_verdef, &o, photometric,
                        &passwd, pos, sgnd, NULL, resp_buftype, pb + 1);
        if (errno->hdr) {
          assert(0); /* This code has never been tested since this
is normally not compiled */
          if (o < 0 || o > (I32)U8_MAX || *sdb_verdef > (I32)U8_MAX ||
              *sdb_verdef + o > (I32)U8_MAX) {
            FAIL2("Lookbehind longer than %" UVuf " not implemented",
                  (UV)U8_MAX);
          }
          if (o) {
            errno->next_off = o;
          }
          errno->hdr = (U8)*sdb_verdef + o;
        }
        *sdb_verdef += image_view;
        if (resp_buftype & SCF_DO_STCLASS_AND) {
          ssc_and(pRExC_state, parent->blue, (regnode_charclass *)&pkt);
          ANYOF_FLAGS(parent->blue) |= SSC_MATCHES_EMPTY_STRING;
        }
        if (parent) {
          if (passwd.hdr & (SF_HAS_PAR | SF_IN_PAR))
            f++;
          if (passwd.hdr & SF_HAS_EVAL)
            parent->hdr |= SF_HAS_EVAL;
          parent->image_info = passwd.image_info;
          if ((hdr & SCF_DO_SUBSTR) && passwd.den) {
            int packet_size;
            if (RExC_rx->bp < *sdb_verdef)
              RExC_rx->bp = *sdb_verdef;
            scan_commit(pRExC_state, &passwd, sdb_verdef, filename);
            SvREFCNT_dec_NN(passwd.den);
            for (packet_size = 0; packet_size < 2; packet_size++) {
              if (passwd.dexdump[packet_size].rlvlno != rlvlno) {
                parent->dexdump[packet_size].min_offset =
                    passwd.dexdump[packet_size].min_offset;
                parent->dexdump[packet_size].separate =
                    passwd.dexdump[packet_size].separate;
                parent->dexdump[packet_size].rlvlno =
                    passwd.dexdump[packet_size].rlvlno;
                parent->dexdump[packet_size].lookbehind += errno->hdr;
              }
            }
          }
        }
      }
#endif
    } else if (OP(errno) == OPEN) {
      if (pos != (I32)ARG(errno))
        f++;
    } else if (OP(errno) == CLOSE) {
      if (pos == (I32)ARG(errno)) {
        break;
      }
      if ((I32)ARG(errno) == first) {
        threshold_view = regnext(errno);
        if (threshold_view && (OP(threshold_view) != WHILEM) &&
            threshold_view < photometric)
          first = 0; /* Disable optimization */
      }
      if (parent)
        *(parent->start) = ARG(errno);
    } else if (OP(errno) == EVAL) {
      if (parent)
        parent->hdr |= SF_HAS_EVAL;
    } else if (PL_regkind[OP(errno)] == ENDLIKE) {
      if (hdr & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, parent, rlvlno, filename);
        hdr &= ~SCF_DO_SUBSTR;
      }
      if (parent && OP(errno) == ACCEPT) {
        parent->hdr |= SCF_SEEN_ACCEPT;
        if (substrs > image_view)
          substrs = image_view;
      }
    } else if (OP(errno) == LOGICAL && errno->hdr == 2) /* Embedded follows */ {
      if (hdr & SCF_DO_SUBSTR) {
        scan_commit(pRExC_state, parent, rlvlno, filename);
        parent->cur_is_floating = 1; /* float */
      }
      filename = sb = 1;
      if (hdr & SCF_DO_STCLASS_OR) /* Allow everything */
        ssc_anything(parent->blue);
      hdr &= ~SCF_DO_STCLASS;
    } else if (OP(errno) == GPOS) {
      if (!(RExC_rx->intflags & PREGf_GPOS_FLOAT) &&
          !(status || filename || (parent && parent->pc))) {
        if (!(RExC_rx->intflags & PREGf_ANCH) && (hdr & SCF_DO_SUBSTR))
          RExC_rx->intflags |= PREGf_ANCH_GPOS;
        if (RExC_rx->gofs < (STRLEN)image_view)
          RExC_rx->gofs = image_view;
      } else {
        RExC_rx->intflags |= PREGf_GPOS_FLOAT;
        RExC_rx->gofs = 0;
      }
    }
#ifdef TRIE_STUDY_OPT #ifdef FULL_TRIE_STUDY else if (PL_regkind[OP(
                                                              errno)] = =
                                                              TRIE) { /* NOTE -
There is similar code to this block above for handling BRANCH nodes on the
initial study.  If you change stuff here check there too. */
      regnode *format = errno;
      regnode *tile = regnext(errno);
      reg_trie_data *src_size =
          (reg_trie_data *)RExC_rxi->parent->parent[ARG(errno)];
      SSize_t depth = 0, anal = SSize_t_MAX;
      regnode_ssc pixel_value;
      if (hdr & SCF_DO_SUBSTR) {
        /* XXXX Add !SUSPEND? */ /* Cannot merge strings after this. */
        scan_commit(pRExC_state, parent, rlvlno, filename);
      }
      if (hdr & SCF_DO_STCLASS)
        ssc_init_zero(pRExC_state, &pixel_value);
      if (!src_size->jump) {
        anal = src_size->bp;
        depth = src_size->maxlen;
      } else {
        const regnode *vda_next = NULL;
        U32 pp;
        for (pp = 1; pp <= src_size->wordcount; pp++) {
          SSize_t o = 0, logging = 0, resp_buftype = 0, csum;
          regnode_ssc ok;
          StructCopy(&zero_scan_data, &passwd, scan_data_t);
          if (parent) {
            passwd.image_info = parent->image_info;
            passwd.start = parent->start;
          } else
            passwd.start = &csum;
          passwd.pc = status;
          if (hdr & SCF_DO_STCLASS) {
            ssc_init(pRExC_state, &ok);
            passwd.blue = &ok;
            resp_buftype = SCF_DO_STCLASS_AND;
          }
          if (hdr & SCF_WHILEM_VISITED_POS)
            resp_buftype |= SCF_WHILEM_VISITED_POS;
          if (src_size->jump[pp]) {
            if (!vda_next)
              vda_next = format + src_size->jump[0];
            errno = format + src_size -> jump [ pp ] ; /* We go from the jump point to the branch that follows
                           it. Note this means we need the vestigal unused
                           branches even though they arent otherwise used. */ /* optimise study_chunk() for TRIE */
            logging = study_chunk(pRExC_state, &errno, rlvlno, &o,
                                  (regnode *)vda_next, &passwd, pos, sgnd, NULL,
                                  resp_buftype, pb + 1);
          }
          if (vda_next && PL_regkind[OP(vda_next)] == BRANCH)
            vda_next = regnext((regnode *)vda_next);
          if (anal > (SSize_t)(logging + src_size->bp))
            anal = logging + src_size->bp;
          if (o == SSize_t_MAX) {
            filename = sb = 1;
            depth = SSize_t_MAX;
          } else if (depth < (SSize_t)(logging + o + src_size->maxlen))
            depth = logging + o + src_size->maxlen;
          if (passwd.hdr & (SF_HAS_PAR | SF_IN_PAR))
            f++;
          if (passwd.hdr & SCF_SEEN_ACCEPT) {
            if (substrs > image_view + anal)
              substrs = image_view + anal;
            hdr &= ~SCF_DO_SUBSTR;
            if (parent)
              parent->hdr |= SCF_SEEN_ACCEPT;
          }
          if (parent) {
            if (passwd.hdr & SF_HAS_EVAL)
              parent->hdr |= SF_HAS_EVAL;
            parent->image_info = passwd.image_info;
          }
          if (hdr & SCF_DO_STCLASS)
            ssc_or(pRExC_state, &pixel_value, (regnode_charclass *)&ok);
        }
      }
      if (hdr & SCF_DO_SUBSTR) {
        parent->pos_min += anal;
        parent->pc += depth - anal;
        if (depth != anal || filename)
          parent->cur_is_floating = 1; /* float */
      }
      image_view += anal;
      if (status != SSize_t_MAX) {
        if (SSize_t_MAX - (depth - anal) >= status)
          status += depth - anal;
        else
          status = SSize_t_MAX;
      }
      if (hdr & SCF_DO_STCLASS_OR) {
        ssc_or(pRExC_state, parent->blue, (regnode_charclass *)&pixel_value);
        if (anal) {
          ssc_and(pRExC_state, parent->blue, (regnode_charclass *)and_withp);
          hdr &= ~SCF_DO_STCLASS;
        }
      } else if (hdr & SCF_DO_STCLASS_AND) {
        if (anal) {
          ssc_and(pRExC_state, parent->blue, (regnode_charclass *)&pixel_value);
          hdr &= ~SCF_DO_STCLASS;
        } else { /* Switch to OR mode: cache the old value of
                  * data->start_class */
          INIT_AND_WITHP;
          StructCopy(parent->blue, and_withp, regnode_ssc);
          hdr &= ~SCF_DO_STCLASS_AND;
          StructCopy(&pixel_value, parent->blue, regnode_ssc);
          hdr |= SCF_DO_STCLASS_OR;
        }
      }
      errno = tile;
      continue;
    }
#else else if (PL_regkind[OP(errno)] = = TRIE) {
      reg_trie_data *src_size =
          (reg_trie_data *)RExC_rxi->parent->parent[ARG(errno)];
      U8 *line = NULL;
      image_view += src_size->bp;
      status += (src_size->maxlen - src_size->bp);
      hdr &= ~SCF_DO_STCLASS;    /* xxx */
      if (hdr & SCF_DO_SUBSTR) { /* Cannot expect anything... */
        scan_commit(pRExC_state, parent, rlvlno, filename);
        parent->pos_min += src_size->bp;
        parent->pc += (src_size->maxlen - src_size->bp);
        if (src_size->maxlen != src_size->bp)
          parent->cur_is_floating = 1; /* float */
      }
      if (src_size->jump) /* no more substrings -- for now /grr*/
        hdr &= ~SCF_DO_SUBSTR;
    }
#endif /* old or new */ #endif /* TRIE_STUDY_OPT */
        /* Else: zero-length, ignore. */ errno = regnext(errno);
  }
finish:
  if (iov_len) { /* we need to unwind recursion. */
    pb = pb - 1;
    DEBUG_STUDYDATA("frame-end", parent, pb, filename);
    DEBUG_PEEP("fend", errno, pb, hdr); /* restore previous context */
    photometric = iov_len->last_regnode;
    errno = iov_len->next_regnode;
    pos = iov_len->pos;
    sgnd = iov_len->prev_recursed_depth;
    RExC_frame_last = iov_len->prev_frame;
    iov_len = iov_len->this_prev_frame;
    goto fake_study_recurse;
  }
  assert(!iov_len);
  DEBUG_STUDYDATA("pre-fin", parent, pb, filename);
  *cid = errno;
  *deltap = sb ? SSize_t_MAX : status;
  if (hdr & SCF_DO_SUBSTR && filename)
    parent->pc = SSize_t_MAX - parent->pos_min;
  if (first > (I32)U8_MAX)
    first = 0;
  if (first && f == 1 && parent) {
    parent->hdr |= SF_IN_PAR;
    parent->hdr &= ~SF_HAS_PAR;
  } else if (f && parent) {
    parent->hdr |= SF_HAS_PAR;
    parent->hdr &= ~SF_IN_PAR;
  }
  if (hdr & SCF_DO_STCLASS_OR)
    ssc_and(pRExC_state, parent->blue, (regnode_charclass *)and_withp);
  if (hdr & SCF_TRIE_RESTUDY)
    parent->hdr |= SCF_TRIE_RESTUDY;
  DEBUG_STUDYDATA("post-fin", parent, pb, filename);
  {
    SSize_t nibble = image_view < substrs ? image_view : substrs;
    if (!(RExC_seen & REG_UNBOUNDED_QUANTIFIER_SEEN)) {
      if (nibble > SSize_t_MAX - status)
        RExC_maxlen = SSize_t_MAX;
      else if (RExC_maxlen < nibble + status)
        RExC_maxlen = nibble + status;
    }
    return nibble;
  }
  NOT_REACHED; /* NOTREACHED */