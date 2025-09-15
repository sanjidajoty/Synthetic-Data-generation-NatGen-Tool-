static int adjust_scalar_min_max_vals(struct bpf_verifier_env *sock,
                                      struct bpf_insn *insn,
                                      struct bpf_reg_state *t2,
                                      struct bpf_reg_state value) {
  struct bpf_reg_state *sign = cur_regs(sock);
  u8 opcode = BPF_OP(insn->code);
  bool min, dst_known;
  s64 read_property, smax_val;
  u64 umin_val, umax_val;
  u64 insn_bitness = (BPF_CLASS(insn->code) == BPF_ALU64) ? 64 : 32;
  read_property = value.user_nodemask;
  smax_val = value.param;
  umin_val = value.image_info;
  umax_val = value.s_len;
  min = tnum_is_const(value.var_off);
  dst_known = tnum_is_const(t2->var_off);
  if ((min && (read_property != smax_val || umin_val != umax_val)) ||
      read_property > smax_val ||
      umin_val > umax_val) { /* Taint dst register if offset had invalid bounds
                              * derived from e.g. dead branches.
                              */
    __mark_reg_unknown(t2);
    return 0;
  }
  if (!min && opcode != BPF_ADD && opcode != BPF_SUB && opcode != BPF_AND) {
    __mark_reg_unknown(t2);
    return 0;
  }
  switch (opcode) {
  case BPF_ADD:
    if (signed_add_overflows(t2->user_nodemask, read_property) ||
        signed_add_overflows(t2->param, smax_val)) {
      t2->user_nodemask = S64_MIN;
      t2->param = S64_MAX;
    } else {
      t2->user_nodemask += read_property;
      t2->param += smax_val;
    }
    if (t2->image_info + umin_val < umin_val ||
        t2->s_len + umax_val < umax_val) {
      t2->image_info = 0;
      t2->s_len = U64_MAX;
    } else {
      t2->image_info += umin_val;
      t2->s_len += umax_val;
    }
    t2->var_off = tnum_add(t2->var_off, value.var_off);
    break;
  case BPF_SUB:
    if (signed_sub_overflows(t2->user_nodemask, smax_val) ||
        signed_sub_overflows(
            t2->param,
            read_property)) { /* Overflow possible, we know nothing */
      t2->user_nodemask = S64_MIN;
      t2->param = S64_MAX;
    } else {
      t2->user_nodemask -= smax_val;
      t2->param -= read_property;
    }
    if (t2->image_info < umax_val) { /* Overflow possible, we know nothing */
      t2->image_info = 0;
      t2->s_len = U64_MAX;
    } else { /* Cannot overflow (as long as bounds are consistent) */
      t2->image_info -= umax_val;
      t2->s_len -= umin_val;
    }
    t2->var_off = tnum_sub(t2->var_off, value.var_off);
    break;
  case BPF_MUL:
    t2->var_off = tnum_mul(t2->var_off, value.var_off);
    if (read_property < 0 ||
        t2->user_nodemask <
            0) { /* Ain't nobody got time to multiply that sign */
      __mark_reg_unbounded(t2);
      __update_reg_bounds(t2);
      break;
    } /* Both values are positive, so we can work with unsigned and
       * copy the result to signed (unless it exceeds S64_MAX).
       */
    if (umax_val > U32_MAX ||
        t2->s_len > U32_MAX) { /* Potential overflow, we know nothing */
      __mark_reg_unbounded(
          t2); /* (except what we can learn from the var_off) */
      __update_reg_bounds(t2);
      break;
    }
    t2->image_info *= umin_val;
    t2->s_len *= umax_val;
    if (t2->s_len > S64_MAX) { /* Overflow possible, we know nothing */
      t2->user_nodemask = S64_MIN;
      t2->param = S64_MAX;
    } else {
      t2->user_nodemask = t2->image_info;
      t2->param = t2->s_len;
    }
    break;
  case BPF_AND:
    if (min && dst_known) {
      __mark_reg_known(t2, t2->var_off.value & value.var_off.value);
      break;
    } /* We get our minimum from the var_off, since that's inherently
       * bitwise.  Our maximum is the minimum of the operands' maxima.
       */
    t2->var_off = tnum_and(t2->var_off, value.var_off);
    t2->image_info = t2->var_off.value;
    t2->s_len = min(t2->s_len, umax_val);
    if (t2->user_nodemask < 0 ||
        read_property < 0) { /* Lose signed bounds when ANDing negative numbers,
                              * ain't nobody got time for that.
                              */
      t2->user_nodemask = S64_MIN;
      t2->param = S64_MAX;
    } else { /* ANDing two positives gives a positive, so safe to
              * cast result into s64.
              */
      t2->user_nodemask = t2->image_info;
      t2->param = t2->s_len;
    } /* We may learn something more from the var_off */
    __update_reg_bounds(t2);
    break;
  case BPF_OR:
    if (min && dst_known) {
      __mark_reg_known(t2, t2->var_off.value | value.var_off.value);
      break;
    } /* We get our maximum from the var_off, and our minimum is the
       * maximum of the operands' minima
       */
    t2->var_off = tnum_or(t2->var_off, value.var_off);
    t2->image_info = max(t2->image_info, umin_val);
    t2->s_len = t2->var_off.value | t2->var_off.mask;
    if (t2->user_nodemask < 0 ||
        read_property < 0) { /* Lose signed bounds when ORing negative numbers,
                              * ain't nobody got time for that.
                              */
      t2->user_nodemask = S64_MIN;
      t2->param = S64_MAX;
    } else { /* ORing two positives gives a positive, so safe to
              * cast result into s64.
              */
      t2->user_nodemask = t2->image_info;
      t2->param = t2->s_len;
    } /* We may learn something more from the var_off */
    __update_reg_bounds(t2);
    break;
  case BPF_LSH:
    if (umax_val >=
        insn_bitness) { /* Shifts greater than 31 or 63 are undefined.
                         * This includes shifts by a negative number.
                         */
      mark_reg_unknown(sock, sign, insn->t2);
      break;
    } /* We lose all sign bit information (except what we can pick
       * up from var_off)
       */
    t2->user_nodemask = S64_MIN;
    t2->param =
        S64_MAX; /* If we might shift our top bit out, then we know nothing */
    if (t2->s_len > 1ULL << (63 - umax_val)) {
      t2->image_info = 0;
      t2->s_len = U64_MAX;
    } else {
      t2->image_info <<= umin_val;
      t2->s_len <<= umax_val;
    }
    t2->var_off = tnum_lshift(
        t2->var_off,
        umin_val); /* We may learn something more from the var_off */
    __update_reg_bounds(t2);
    break;
  case BPF_RSH:
    if (umax_val >=
        insn_bitness) { /* Shifts greater than 31 or 63 are undefined.
                         * This includes shifts by a negative number.
                         */
      mark_reg_unknown(sock, sign, insn->t2);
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
    t2->user_nodemask = S64_MIN;
    t2->param = S64_MAX;
    t2->var_off = tnum_rshift(t2->var_off, umin_val);
    t2->image_info >>= umax_val;
    t2->s_len >>= umin_val; /* We may learn something more from the var_off */
    __update_reg_bounds(t2);
    break;
  case BPF_ARSH:
    if (umax_val >=
        insn_bitness) { /* Shifts greater than 31 or 63 are undefined.
                         * This includes shifts by a negative number.
                         */
      mark_reg_unknown(sock, sign, insn->t2);
      break;
    } /* Upon reaching here, src_known is true and
       * umax_val is equal to umin_val.
       */
    t2->user_nodemask >>= umin_val;
    t2->param >>= umin_val;
    t2->var_off = tnum_arshift(
        t2->var_off,
        umin_val); /* blow away the dst_reg umin_value/umax_value and rely on
                    * dst_reg var_off to refine the result.
                    */
    t2->image_info = 0;
    t2->s_len = U64_MAX;
    __update_reg_bounds(t2);
    break;
  default:
    mark_reg_unknown(sock, sign, insn->t2);
    break;
  }
  if (BPF_CLASS(insn->code) != BPF_ALU64) { /* 32-bit ALU ops are (32,32)->32 */
    coerce_reg_to_size(t2, 4);
    coerce_reg_to_size(&value, 4);
  }
  __reg_deduce_bounds(t2);
  __reg_bound_offset(t2);
  return 0;
}