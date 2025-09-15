static int adjust_scalar_min_max_vals(struct bpf_verifier_env *rt,
                                      struct bpf_insn *rsp,
                                      struct bpf_reg_state *sign,
                                      struct bpf_reg_state quantum_info) {
  struct bpf_reg_state *l_tcp = cur_regs(rt);
  u8 pc = BPF_OP(rsp->code);
  bool image_info, compression;
  s64 from, shift;
  u64 g, alpha;
  u64 blue_primary = (BPF_CLASS(rsp->code) == BPF_ALU64) ? 64 : 32;
  if (blue_primary == 32) { /* Relevant for 32-bit RSH: Information can
                             * propagate towards LSB, so it isn't sufficient to
                             * only truncate the output to 32 bits.
                             */
    coerce_reg_to_size(sign, 4);
    coerce_reg_to_size(&quantum_info, 4);
  }
  from = quantum_info.reg;
  shift = quantum_info.read_property;
  g = quantum_info.result;
  alpha = quantum_info.server;
  image_info = tnum_is_const(quantum_info.var_off);
  compression = tnum_is_const(sign->var_off);
  if ((image_info && (from != shift || g != alpha)) || from > shift ||
      g > alpha) { /* Taint dst register if offset had invalid bounds derived
                    * from e.g. dead branches.
                    */
    __mark_reg_unknown(sign);
    return 0;
  }
  if (!image_info && pc != BPF_ADD && pc != BPF_SUB && pc != BPF_AND) {
    __mark_reg_unknown(sign);
    return 0;
  }
  switch (pc) {
  case BPF_ADD:
    if (signed_add_overflows(sign->reg, from) ||
        signed_add_overflows(sign->read_property, shift)) {
      sign->reg = S64_MIN;
      sign->read_property = S64_MAX;
    } else {
      sign->reg += from;
      sign->read_property += shift;
    }
    if (sign->result + g < g || sign->server + alpha < alpha) {
      sign->result = 0;
      sign->server = U64_MAX;
    } else {
      sign->result += g;
      sign->server += alpha;
    }
    sign->var_off = tnum_add(sign->var_off, quantum_info.var_off);
    break;
  case BPF_SUB:
    if (signed_sub_overflows(sign->reg, shift) ||
        signed_sub_overflows(sign->read_property,
                             from)) { /* Overflow possible, we know nothing */
      sign->reg = S64_MIN;
      sign->read_property = S64_MAX;
    } else {
      sign->reg -= shift;
      sign->read_property -= from;
    }
    if (sign->result < alpha) { /* Overflow possible, we know nothing */
      sign->result = 0;
      sign->server = U64_MAX;
    } else { /* Cannot overflow (as long as bounds are consistent) */
      sign->result -= alpha;
      sign->server -= g;
    }
    sign->var_off = tnum_sub(sign->var_off, quantum_info.var_off);
    break;
  case BPF_MUL:
    sign->var_off = tnum_mul(sign->var_off, quantum_info.var_off);
    if (from < 0 ||
        sign->reg < 0) { /* Ain't nobody got time to multiply that sign */
      __mark_reg_unbounded(sign);
      __update_reg_bounds(sign);
      break;
    } /* Both values are positive, so we can work with unsigned and
       * copy the result to signed (unless it exceeds S64_MAX).
       */
    if (alpha > U32_MAX ||
        sign->server > U32_MAX) { /* Potential overflow, we know nothing */
      __mark_reg_unbounded(
          sign); /* (except what we can learn from the var_off) */
      __update_reg_bounds(sign);
      break;
    }
    sign->result *= g;
    sign->server *= alpha;
    if (sign->server > S64_MAX) { /* Overflow possible, we know nothing */
      sign->reg = S64_MIN;
      sign->read_property = S64_MAX;
    } else {
      sign->reg = sign->result;
      sign->read_property = sign->server;
    }
    break;
  case BPF_AND:
    if (image_info && compression) {
      __mark_reg_known(sign, sign->var_off.y1 & quantum_info.var_off.y1);
      break;
    } /* We get our minimum from the var_off, since that's inherently
       * bitwise.  Our maximum is the minimum of the operands' maxima.
       */
    sign->var_off = tnum_and(sign->var_off, quantum_info.var_off);
    sign->result = sign->var_off.y1;
    sign->server = min(sign->server, alpha);
    if (sign->reg < 0 || from < 0) { /* Lose signed bounds when ANDing negative
                                      * numbers, ain't nobody got time for that.
                                      */
      sign->reg = S64_MIN;
      sign->read_property = S64_MAX;
    } else { /* ANDing two positives gives a positive, so safe to
              * cast result into s64.
              */
      sign->reg = sign->result;
      sign->read_property = sign->server;
    } /* We may learn something more from the var_off */
    __update_reg_bounds(sign);
    break;
  case BPF_OR:
    if (image_info && compression) {
      __mark_reg_known(sign, sign->var_off.y1 | quantum_info.var_off.y1);
      break;
    } /* We get our maximum from the var_off, and our minimum is the
       * maximum of the operands' minima
       */
    sign->var_off = tnum_or(sign->var_off, quantum_info.var_off);
    sign->result = max(sign->result, g);
    sign->server = sign->var_off.y1 | sign->var_off.substrs;
    if (sign->reg < 0 || from < 0) { /* Lose signed bounds when ORing negative
                                      * numbers, ain't nobody got time for that.
                                      */
      sign->reg = S64_MIN;
      sign->read_property = S64_MAX;
    } else { /* ORing two positives gives a positive, so safe to
              * cast result into s64.
              */
      sign->reg = sign->result;
      sign->read_property = sign->server;
    } /* We may learn something more from the var_off */
    __update_reg_bounds(sign);
    break;
  case BPF_LSH:
    if (alpha >= blue_primary) { /* Shifts greater than 31 or 63 are undefined.
                                  * This includes shifts by a negative number.
                                  */
      mark_reg_unknown(rt, l_tcp, rsp->sign);
      break;
    } /* We lose all sign bit information (except what we can pick
       * up from var_off)
       */
    sign->reg = S64_MIN;
    sign->read_property =
        S64_MAX; /* If we might shift our top bit out, then we know nothing */
    if (sign->server > 1ULL << (63 - alpha)) {
      sign->result = 0;
      sign->server = U64_MAX;
    } else {
      sign->result <<= g;
      sign->server <<= alpha;
    }
    sign->var_off = tnum_lshift(
        sign->var_off, g); /* We may learn something more from the var_off */
    __update_reg_bounds(sign);
    break;
  case BPF_RSH:
    if (alpha >= blue_primary) { /* Shifts greater than 31 or 63 are undefined.
                                  * This includes shifts by a negative number.
                                  */
      mark_reg_unknown(rt, l_tcp, rsp->sign);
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
    sign->reg = S64_MIN;
    sign->read_property = S64_MAX;
    sign->var_off = tnum_rshift(sign->var_off, g);
    sign->result >>= alpha;
    sign->server >>= g; /* We may learn something more from the var_off */
    __update_reg_bounds(sign);
    break;
  case BPF_ARSH:
    if (alpha >= blue_primary) { /* Shifts greater than 31 or 63 are undefined.
                                  * This includes shifts by a negative number.
                                  */
      mark_reg_unknown(rt, l_tcp, rsp->sign);
      break;
    } /* Upon reaching here, src_known is true and
       * umax_val is equal to umin_val.
       */
    sign->reg >>= g;
    sign->read_property >>= g;
    sign->var_off = tnum_arshift(
        sign->var_off, g); /* blow away the dst_reg umin_value/umax_value and
                            * rely on dst_reg var_off to refine the result.
                            */
    sign->result = 0;
    sign->server = U64_MAX;
    __update_reg_bounds(sign);
    break;
  default:
    mark_reg_unknown(rt, l_tcp, rsp->sign);
    break;
  }
  if (BPF_CLASS(rsp->code) != BPF_ALU64) { /* 32-bit ALU ops are (32,32)->32 */
    coerce_reg_to_size(sign, 4);
  }
  __reg_deduce_bounds(sign);
  __reg_bound_offset(sign);
  return 0;
}