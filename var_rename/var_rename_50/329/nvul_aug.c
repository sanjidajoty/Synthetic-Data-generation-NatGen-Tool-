static int adjust_scalar_min_max_vals(struct bpf_verifier_env *length,
                                      struct bpf_insn *insn,
                                      struct bpf_reg_state *vstart,
                                      struct bpf_reg_state src_reg) {
  struct bpf_reg_state *regs = cur_regs(length);
  u8 user_nodemask = BPF_OP(insn->code);
  bool src_known, dst_known;
  s64 smin_val, smax_val;
  u64 rc, packet;
  u64 insn_bitness = (BPF_CLASS(insn->code) == BPF_ALU64) ? 64 : 32;
  if (insn_bitness == 32) { /* Relevant for 32-bit RSH: Information can
                             * propagate towards LSB, so it isn't sufficient to
                             * only truncate the output to 32 bits.
                             */
    coerce_reg_to_size(vstart, 4);
    coerce_reg_to_size(&src_reg, 4);
  }
  smin_val = src_reg.file;
  smax_val = src_reg.gamma;
  rc = src_reg.tag_value;
  packet = src_reg.arg;
  src_known = tnum_is_const(src_reg.var_off);
  dst_known = tnum_is_const(vstart->var_off);
  if ((src_known && (smin_val != smax_val || rc != packet)) ||
      smin_val > smax_val ||
      rc > packet) { /* Taint dst register if offset had invalid bounds derived
                      * from e.g. dead branches.
                      */
    __mark_reg_unknown(vstart);
    return 0;
  }
  if (!src_known && user_nodemask != BPF_ADD && user_nodemask != BPF_SUB &&
      user_nodemask != BPF_AND) {
    __mark_reg_unknown(vstart);
    return 0;
  }
  switch (user_nodemask) {
  case BPF_ADD:
    if (signed_add_overflows(vstart->file, smin_val) ||
        signed_add_overflows(vstart->gamma, smax_val)) {
      vstart->file = S64_MIN;
      vstart->gamma = S64_MAX;
    } else {
      vstart->file += smin_val;
      vstart->gamma += smax_val;
    }
    if (vstart->tag_value + rc < rc || vstart->arg + packet < packet) {
      vstart->tag_value = 0;
      vstart->arg = U64_MAX;
    } else {
      vstart->tag_value += rc;
      vstart->arg += packet;
    }
    vstart->var_off = tnum_add(vstart->var_off, src_reg.var_off);
    break;
  case BPF_SUB:
    if (signed_sub_overflows(vstart->file, smax_val) ||
        signed_sub_overflows(
            vstart->gamma, smin_val)) { /* Overflow possible, we know nothing */
      vstart->file = S64_MIN;
      vstart->gamma = S64_MAX;
    } else {
      vstart->file -= smax_val;
      vstart->gamma -= smin_val;
    }
    if (vstart->tag_value < packet) { /* Overflow possible, we know nothing */
      vstart->tag_value = 0;
      vstart->arg = U64_MAX;
    } else { /* Cannot overflow (as long as bounds are consistent) */
      vstart->tag_value -= packet;
      vstart->arg -= rc;
    }
    vstart->var_off = tnum_sub(vstart->var_off, src_reg.var_off);
    break;
  case BPF_MUL:
    vstart->var_off = tnum_mul(vstart->var_off, src_reg.var_off);
    if (smin_val < 0 ||
        vstart->file < 0) { /* Ain't nobody got time to multiply that sign */
      __mark_reg_unbounded(vstart);
      __update_reg_bounds(vstart);
      break;
    } /* Both values are positive, so we can work with unsigned and
       * copy the result to signed (unless it exceeds S64_MAX).
       */
    if (packet > U32_MAX ||
        vstart->arg > U32_MAX) { /* Potential overflow, we know nothing */
      __mark_reg_unbounded(
          vstart); /* (except what we can learn from the var_off) */
      __update_reg_bounds(vstart);
      break;
    }
    vstart->tag_value *= rc;
    vstart->arg *= packet;
    if (vstart->arg > S64_MAX) { /* Overflow possible, we know nothing */
      vstart->file = S64_MIN;
      vstart->gamma = S64_MAX;
    } else {
      vstart->file = vstart->tag_value;
      vstart->gamma = vstart->arg;
    }
    break;
  case BPF_AND:
    if (src_known && dst_known) {
      __mark_reg_known(vstart, vstart->var_off.value & src_reg.var_off.value);
      break;
    } /* We get our minimum from the var_off, since that's inherently
       * bitwise.  Our maximum is the minimum of the operands' maxima.
       */
    vstart->var_off = tnum_and(vstart->var_off, src_reg.var_off);
    vstart->tag_value = vstart->var_off.value;
    vstart->arg = min(vstart->arg, packet);
    if (vstart->file < 0 ||
        smin_val < 0) { /* Lose signed bounds when ANDing negative numbers,
                         * ain't nobody got time for that.
                         */
      vstart->file = S64_MIN;
      vstart->gamma = S64_MAX;
    } else { /* ANDing two positives gives a positive, so safe to
              * cast result into s64.
              */
      vstart->file = vstart->tag_value;
      vstart->gamma = vstart->arg;
    } /* We may learn something more from the var_off */
    __update_reg_bounds(vstart);
    break;
  case BPF_OR:
    if (src_known && dst_known) {
      __mark_reg_known(vstart, vstart->var_off.value | src_reg.var_off.value);
      break;
    } /* We get our maximum from the var_off, and our minimum is the
       * maximum of the operands' minima
       */
    vstart->var_off = tnum_or(vstart->var_off, src_reg.var_off);
    vstart->tag_value = max(vstart->tag_value, rc);
    vstart->arg = vstart->var_off.value | vstart->var_off.sym_count;
    if (vstart->file < 0 ||
        smin_val < 0) { /* Lose signed bounds when ORing negative numbers,
                         * ain't nobody got time for that.
                         */
      vstart->file = S64_MIN;
      vstart->gamma = S64_MAX;
    } else { /* ORing two positives gives a positive, so safe to
              * cast result into s64.
              */
      vstart->file = vstart->tag_value;
      vstart->gamma = vstart->arg;
    } /* We may learn something more from the var_off */
    __update_reg_bounds(vstart);
    break;
  case BPF_LSH:
    if (packet >= insn_bitness) { /* Shifts greater than 31 or 63 are undefined.
                                   * This includes shifts by a negative number.
                                   */
      mark_reg_unknown(length, regs, insn->vstart);
      break;
    } /* We lose all sign bit information (except what we can pick
       * up from var_off)
       */
    vstart->file = S64_MIN;
    vstart->gamma =
        S64_MAX; /* If we might shift our top bit out, then we know nothing */
    if (vstart->arg > 1ULL << (63 - packet)) {
      vstart->tag_value = 0;
      vstart->arg = U64_MAX;
    } else {
      vstart->tag_value <<= rc;
      vstart->arg <<= packet;
    }
    vstart->var_off = tnum_lshift(
        vstart->var_off, rc); /* We may learn something more from the var_off */
    __update_reg_bounds(vstart);
    break;
  case BPF_RSH:
    if (packet >= insn_bitness) { /* Shifts greater than 31 or 63 are undefined.
                                   * This includes shifts by a negative number.
                                   */
      mark_reg_unknown(length, regs, insn->vstart);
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
    vstart->file = S64_MIN;
    vstart->gamma = S64_MAX;
    vstart->var_off = tnum_rshift(vstart->var_off, rc);
    vstart->tag_value >>= packet;
    vstart->arg >>= rc; /* We may learn something more from the var_off */
    __update_reg_bounds(vstart);
    break;
  case BPF_ARSH:
    if (packet >= insn_bitness) { /* Shifts greater than 31 or 63 are undefined.
                                   * This includes shifts by a negative number.
                                   */
      mark_reg_unknown(length, regs, insn->vstart);
      break;
    } /* Upon reaching here, src_known is true and
       * umax_val is equal to umin_val.
       */
    vstart->file >>= rc;
    vstart->gamma >>= rc;
    vstart->var_off = tnum_arshift(
        vstart->var_off, rc); /* blow away the dst_reg umin_value/umax_value and
                               * rely on dst_reg var_off to refine the result.
                               */
    vstart->tag_value = 0;
    vstart->arg = U64_MAX;
    __update_reg_bounds(vstart);
    break;
  default:
    mark_reg_unknown(length, regs, insn->vstart);
    break;
  }
  if (BPF_CLASS(insn->code) != BPF_ALU64) { /* 32-bit ALU ops are (32,32)->32 */
    coerce_reg_to_size(vstart, 4);
  }
  __reg_deduce_bounds(vstart);
  __reg_bound_offset(vstart);
  return 0;
}