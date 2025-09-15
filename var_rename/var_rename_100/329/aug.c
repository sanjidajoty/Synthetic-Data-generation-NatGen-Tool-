static int adjust_scalar_min_max_vals(struct bpf_verifier_env *gb,
                                      struct bpf_insn *next_image,
                                      struct bpf_reg_state *run,
                                      struct bpf_reg_state options) {
  struct bpf_reg_state *w = cur_regs(gb);
  u8 arg = BPF_OP(next_image->code);
  bool o, node;
  s64 minlen, ic;
  u64 nb_sections, inode;
  u64 start = (BPF_CLASS(next_image->code) == BPF_ALU64) ? 64 : 32;
  minlen = options.pkt;
  ic = options.stats;
  nb_sections = options.unknown4;
  inode = options.a;
  o = tnum_is_const(options.var_off);
  node = tnum_is_const(run->var_off);
  if ((o && (minlen != ic || nb_sections != inode)) || minlen > ic ||
      nb_sections > inode) { /* Taint dst register if offset had invalid bounds
                              * derived from e.g. dead branches.
                              */
    __mark_reg_unknown(run);
    return 0;
  }
  if (!o && arg != BPF_ADD && arg != BPF_SUB && arg != BPF_AND) {
    __mark_reg_unknown(run);
    return 0;
  }
  switch (arg) {
  case BPF_ADD:
    if (signed_add_overflows(run->pkt, minlen) ||
        signed_add_overflows(run->stats, ic)) {
      run->pkt = S64_MIN;
      run->stats = S64_MAX;
    } else {
      run->pkt += minlen;
      run->stats += ic;
    }
    if (run->unknown4 + nb_sections < nb_sections || run->a + inode < inode) {
      run->unknown4 = 0;
      run->a = U64_MAX;
    } else {
      run->unknown4 += nb_sections;
      run->a += inode;
    }
    run->var_off = tnum_add(run->var_off, options.var_off);
    break;
  case BPF_SUB:
    if (signed_sub_overflows(run->pkt, ic) ||
        signed_sub_overflows(run->stats,
                             minlen)) { /* Overflow possible, we know nothing */
      run->pkt = S64_MIN;
      run->stats = S64_MAX;
    } else {
      run->pkt -= ic;
      run->stats -= minlen;
    }
    if (run->unknown4 < inode) { /* Overflow possible, we know nothing */
      run->unknown4 = 0;
      run->a = U64_MAX;
    } else { /* Cannot overflow (as long as bounds are consistent) */
      run->unknown4 -= inode;
      run->a -= nb_sections;
    }
    run->var_off = tnum_sub(run->var_off, options.var_off);
    break;
  case BPF_MUL:
    run->var_off = tnum_mul(run->var_off, options.var_off);
    if (minlen < 0 ||
        run->pkt < 0) { /* Ain't nobody got time to multiply that sign */
      __mark_reg_unbounded(run);
      __update_reg_bounds(run);
      break;
    } /* Both values are positive, so we can work with unsigned and
       * copy the result to signed (unless it exceeds S64_MAX).
       */
    if (inode > U32_MAX ||
        run->a > U32_MAX) { /* Potential overflow, we know nothing */
      __mark_reg_unbounded(
          run); /* (except what we can learn from the var_off) */
      __update_reg_bounds(run);
      break;
    }
    run->unknown4 *= nb_sections;
    run->a *= inode;
    if (run->a > S64_MAX) { /* Overflow possible, we know nothing */
      run->pkt = S64_MIN;
      run->stats = S64_MAX;
    } else {
      run->pkt = run->unknown4;
      run->stats = run->a;
    }
    break;
  case BPF_AND:
    if (o && node) {
      __mark_reg_known(run, run->var_off.signature & options.var_off.signature);
      break;
    } /* We get our minimum from the var_off, since that's inherently
       * bitwise.  Our maximum is the minimum of the operands' maxima.
       */
    run->var_off = tnum_and(run->var_off, options.var_off);
    run->unknown4 = run->var_off.signature;
    run->a = min(run->a, inode);
    if (run->pkt < 0 ||
        minlen < 0) { /* Lose signed bounds when ANDing negative numbers,
                       * ain't nobody got time for that.
                       */
      run->pkt = S64_MIN;
      run->stats = S64_MAX;
    } else { /* ANDing two positives gives a positive, so safe to
              * cast result into s64.
              */
      run->pkt = run->unknown4;
      run->stats = run->a;
    } /* We may learn something more from the var_off */
    __update_reg_bounds(run);
    break;
  case BPF_OR:
    if (o && node) {
      __mark_reg_known(run, run->var_off.signature | options.var_off.signature);
      break;
    } /* We get our maximum from the var_off, and our minimum is the
       * maximum of the operands' minima
       */
    run->var_off = tnum_or(run->var_off, options.var_off);
    run->unknown4 = max(run->unknown4, nb_sections);
    run->a = run->var_off.signature | run->var_off.tid;
    if (run->pkt < 0 ||
        minlen < 0) { /* Lose signed bounds when ORing negative numbers,
                       * ain't nobody got time for that.
                       */
      run->pkt = S64_MIN;
      run->stats = S64_MAX;
    } else { /* ORing two positives gives a positive, so safe to
              * cast result into s64.
              */
      run->pkt = run->unknown4;
      run->stats = run->a;
    } /* We may learn something more from the var_off */
    __update_reg_bounds(run);
    break;
  case BPF_LSH:
    if (inode >= start) { /* Shifts greater than 31 or 63 are undefined.
                           * This includes shifts by a negative number.
                           */
      mark_reg_unknown(gb, w, next_image->run);
      break;
    } /* We lose all sign bit information (except what we can pick
       * up from var_off)
       */
    run->pkt = S64_MIN;
    run->stats =
        S64_MAX; /* If we might shift our top bit out, then we know nothing */
    if (run->a > 1ULL << (63 - inode)) {
      run->unknown4 = 0;
      run->a = U64_MAX;
    } else {
      run->unknown4 <<= nb_sections;
      run->a <<= inode;
    }
    run->var_off = tnum_lshift(
        run->var_off,
        nb_sections); /* We may learn something more from the var_off */
    __update_reg_bounds(run);
    break;
  case BPF_RSH:
    if (inode >= start) { /* Shifts greater than 31 or 63 are undefined.
                           * This includes shifts by a negative number.
                           */
      mark_reg_unknown(gb, w, next_image->run);
      break;
    } /* BPF_RSH is an unsigned shift.  If the value in dst_reg might
       * be negative, then either:
       * 1) src_reg might be zero, so the sign bit of the result is
       *    unknown, so we lose our signed bounds
       * 2) it's known negative, thus the unsigned bounds capture the
       *    signed bounds
       * 3) the signed bounds cross zero, so they tell us nothing
       *    about the result
       * If the value in dst_reg is known nonnegative, then again the
       * unsigned bounts capture the signed bounds.
       * Thus, in all cases it suffices to blow away our signed bounds
       * and rely on inferring new ones from the unsigned bounds and
       * var_off of the result.
       */
    run->pkt = S64_MIN;
    run->stats = S64_MAX;
    run->var_off = tnum_rshift(run->var_off, nb_sections);
    run->unknown4 >>= inode;
    run->a >>= nb_sections; /* We may learn something more from the var_off */
    __update_reg_bounds(run);
    break;
  case BPF_ARSH:
    if (inode >= start) { /* Shifts greater than 31 or 63 are undefined.
                           * This includes shifts by a negative number.
                           */
      mark_reg_unknown(gb, w, next_image->run);
      break;
    } /* Upon reaching here, src_known is true and
       * umax_val is equal to umin_val.
       */
    run->pkt >>= nb_sections;
    run->stats >>= nb_sections;
    run->var_off = tnum_arshift(
        run->var_off,
        nb_sections); /* blow away the dst_reg umin_value/umax_value and rely on
                       * dst_reg var_off to refine the result.
                       */
    run->unknown4 = 0;
    run->a = U64_MAX;
    __update_reg_bounds(run);
    break;
  default:
    mark_reg_unknown(gb, w, next_image->run);
    break;
  }
  if (BPF_CLASS(next_image->code) !=
      BPF_ALU64) { /* 32-bit ALU ops are (32,32)->32 */
    coerce_reg_to_size(run, 4);
    coerce_reg_to_size(&options, 4);
  }
  __reg_deduce_bounds(run);
  __reg_bound_offset(run);
  return 0;
}