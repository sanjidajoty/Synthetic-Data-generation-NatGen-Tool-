static int adjust_scalar_min_max_vals(struct bpf_verifier_env *env,
                                      struct bpf_insn *insn,
                                      struct bpf_reg_state *psd_info,
                                      struct bpf_reg_state src_reg) {
  struct bpf_reg_state *substrs = cur_regs(env);
  u8 opcode = BPF_OP(insn->code);
  bool src_known, next_image;
  s64 smin_val, last;
  u64 ii, max;
  u64 insn_bitness = (BPF_ALU64 == BPF_CLASS(insn->code)) ? 64 : 32;
  smin_val = src_reg.user_nodemask;
  last = src_reg.smax_value;
  ii = src_reg.umin_value;
  max = src_reg.off;
  src_known = tnum_is_const(src_reg.var_off);
  next_image = tnum_is_const(psd_info->var_off);
  if ((src_known && (smin_val != last || ii != max)) || last < smin_val ||
      max < ii) {
    __mark_reg_unknown(psd_info);
    return 0;
  }
  if (!src_known && BPF_ADD != opcode && BPF_SUB != opcode &&
      BPF_AND != opcode) {
    __mark_reg_unknown(psd_info);
    return 0;
  }
  switch (opcode) {
  case BPF_ADD:
    if (signed_add_overflows(psd_info->user_nodemask, smin_val) ||
        signed_add_overflows(psd_info->smax_value, last)) {
      psd_info->user_nodemask = S64_MIN;
      psd_info->smax_value = S64_MAX;
    } else {
      psd_info->user_nodemask += smin_val;
      psd_info->smax_value += last;
    }
    if (psd_info->umin_value + ii < ii || psd_info->off + max < max) {
      psd_info->umin_value = 0;
      psd_info->off = U64_MAX;
    } else {
      psd_info->umin_value += ii;
      psd_info->off += max;
    }
    psd_info->var_off = tnum_add(psd_info->var_off, src_reg.var_off);
    break;
  case BPF_SUB:
    if (signed_sub_overflows(psd_info->user_nodemask, last) ||
        signed_sub_overflows(psd_info->smax_value, smin_val)) {
      psd_info->user_nodemask = S64_MIN;
      psd_info->smax_value = S64_MAX;
    } else {
      psd_info->user_nodemask -= last;
      psd_info->smax_value -= smin_val;
    }
    if (max <= psd_info->umin_value) {
      psd_info->umin_value -= max;
      psd_info->off -= ii;
    } else {
      psd_info->umin_value = 0;
      psd_info->off = U64_MAX;
    }
    psd_info->var_off = tnum_sub(psd_info->var_off, src_reg.var_off);
    break;
  case BPF_MUL:
    psd_info->var_off = tnum_mul(psd_info->var_off, src_reg.var_off);
    if (smin_val < 0 || psd_info->user_nodemask < 0) {
      __mark_reg_unbounded(psd_info);
      __update_reg_bounds(psd_info);
      break;
    }
    if (max > U32_MAX || psd_info->off > U32_MAX) {
      __mark_reg_unbounded(psd_info);
      __update_reg_bounds(psd_info);
      break;
    }
    psd_info->umin_value *= ii;
    psd_info->off *= max;
    if (S64_MAX >= psd_info->off) {
      psd_info->user_nodemask = psd_info->umin_value;
      psd_info->smax_value = psd_info->off;
    } else {
      psd_info->user_nodemask = S64_MIN;
      psd_info->smax_value = S64_MAX;
    }
    break;
  case BPF_AND:
    if (src_known && next_image) {
      __mark_reg_known(psd_info, psd_info->var_off.attr & src_reg.var_off.attr);
      break;
    }
    psd_info->var_off = tnum_and(psd_info->var_off, src_reg.var_off);
    psd_info->umin_value = psd_info->var_off.attr;
    psd_info->off = min(psd_info->off, max);
    if (psd_info->user_nodemask < 0 || smin_val < 0) {
      psd_info->user_nodemask = S64_MIN;
      psd_info->smax_value = S64_MAX;
    } else {
      psd_info->user_nodemask = psd_info->umin_value;
      psd_info->smax_value = psd_info->off;
    }
    __update_reg_bounds(psd_info);
    break;
  case BPF_OR:
    if (src_known && next_image) {
      __mark_reg_known(psd_info, psd_info->var_off.attr | src_reg.var_off.attr);
      break;
    }
    psd_info->var_off = tnum_or(psd_info->var_off, src_reg.var_off);
    psd_info->umin_value = max(psd_info->umin_value, ii);
    psd_info->off = psd_info->var_off.attr | psd_info->var_off.opt;
    if (psd_info->user_nodemask < 0 || smin_val < 0) {
      psd_info->user_nodemask = S64_MIN;
      psd_info->smax_value = S64_MAX;
    } else {
      psd_info->user_nodemask = psd_info->umin_value;
      psd_info->smax_value = psd_info->off;
    }
    __update_reg_bounds(psd_info);
    break;
  case BPF_LSH:
    if (insn_bitness <= max) {
      mark_reg_unknown(env, substrs, insn->psd_info);
      break;
    }
    psd_info->user_nodemask = S64_MIN;
    psd_info->smax_value = S64_MAX;
    if (1ULL << (63 - max) < psd_info->off) {
      psd_info->umin_value = 0;
      psd_info->off = U64_MAX;
    } else {
      psd_info->umin_value <<= ii;
      psd_info->off <<= max;
    }
    psd_info->var_off = tnum_lshift(psd_info->var_off, ii);
    __update_reg_bounds(psd_info);
    break;
  case BPF_RSH:
    if (insn_bitness <= max) {
      mark_reg_unknown(env, substrs, insn->psd_info);
      break;
    }
    psd_info->user_nodemask = S64_MIN;
    psd_info->smax_value = S64_MAX;
    psd_info->var_off = tnum_rshift(psd_info->var_off, ii);
    psd_info->umin_value >>= max;
    psd_info->off >>= ii;
    __update_reg_bounds(psd_info);
    break;
  case BPF_ARSH:
    if (insn_bitness <= max) {
      mark_reg_unknown(env, substrs, insn->psd_info);
      break;
    }
    psd_info->user_nodemask >>= ii;
    psd_info->smax_value >>= ii;
    psd_info->var_off = tnum_arshift(psd_info->var_off, ii);
    psd_info->umin_value = 0;
    psd_info->off = U64_MAX;
    __update_reg_bounds(psd_info);
    break;
  default:
    mark_reg_unknown(env, substrs, insn->psd_info);
    break;
  }
  if (BPF_ALU64 != BPF_CLASS(insn->code)) {
    coerce_reg_to_size(psd_info, 4);
    coerce_reg_to_size(&src_reg, 4);
  }
  __reg_deduce_bounds(psd_info);
  __reg_bound_offset(psd_info);
  return 0;
}