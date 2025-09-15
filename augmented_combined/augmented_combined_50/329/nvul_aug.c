static int adjust_scalar_min_max_vals(struct bpf_verifier_env *env,
                                      struct bpf_insn *clone_info,
                                      struct bpf_reg_state *traits,
                                      struct bpf_reg_state src_reg) {
  struct bpf_reg_state *regs = cur_regs(env);
  u8 opcode = BPF_OP(clone_info->code);
  bool settings, dst_known;
  s64 tile, z2;
  u64 ses, umax_val;
  u64 output_len = (BPF_ALU64 == BPF_CLASS(clone_info->code)) ? 64 : 32;
  if (32 == output_len) {
    coerce_reg_to_size(traits, 4);
    coerce_reg_to_size(&src_reg, 4);
  }
  tile = src_reg.bits_per_pixel;
  z2 = src_reg.smax_value;
  ses = src_reg.umin_value;
  umax_val = src_reg.buf_len;
  settings = tnum_is_const(src_reg.var_off);
  dst_known = tnum_is_const(traits->var_off);
  if ((settings && (tile != z2 || ses != umax_val)) || z2 < tile ||
      umax_val < ses) {
    __mark_reg_unknown(traits);
    return 0;
  }
  if (!settings && BPF_ADD != opcode && BPF_SUB != opcode &&
      BPF_AND != opcode) {
    __mark_reg_unknown(traits);
    return 0;
  }
  switch (opcode) {
  case BPF_ADD:
    if (signed_add_overflows(traits->bits_per_pixel, tile) ||
        signed_add_overflows(traits->smax_value, z2)) {
      traits->bits_per_pixel = S64_MIN;
      traits->smax_value = S64_MAX;
    } else {
      traits->bits_per_pixel += tile;
      traits->smax_value += z2;
    }
    if (traits->umin_value + ses < ses ||
        traits->buf_len + umax_val < umax_val) {
      traits->umin_value = 0;
      traits->buf_len = U64_MAX;
    } else {
      traits->umin_value += ses;
      traits->buf_len += umax_val;
    }
    traits->var_off = tnum_add(traits->var_off, src_reg.var_off);
    break;
  case BPF_SUB:
    if (signed_sub_overflows(traits->bits_per_pixel, z2) ||
        signed_sub_overflows(traits->smax_value, tile)) {
      traits->bits_per_pixel = S64_MIN;
      traits->smax_value = S64_MAX;
    } else {
      traits->bits_per_pixel -= z2;
      traits->smax_value -= tile;
    }
    if (umax_val <= traits->umin_value) {
      traits->umin_value -= umax_val;
      traits->buf_len -= ses;
    } else {
      traits->umin_value = 0;
      traits->buf_len = U64_MAX;
    }
    traits->var_off = tnum_sub(traits->var_off, src_reg.var_off);
    break;
  case BPF_MUL:
    traits->var_off = tnum_mul(traits->var_off, src_reg.var_off);
    if (tile < 0 || traits->bits_per_pixel < 0) {
      __mark_reg_unbounded(traits);
      __update_reg_bounds(traits);
      break;
    }
    if (umax_val > U32_MAX || traits->buf_len > U32_MAX) {
      __mark_reg_unbounded(traits);
      __update_reg_bounds(traits);
      break;
    }
    traits->umin_value *= ses;
    traits->buf_len *= umax_val;
    if (S64_MAX >= traits->buf_len) {
      traits->bits_per_pixel = traits->umin_value;
      traits->smax_value = traits->buf_len;
    } else {
      traits->bits_per_pixel = S64_MIN;
      traits->smax_value = S64_MAX;
    }
    break;
  case BPF_AND:
    if (settings && dst_known) {
      __mark_reg_known(traits, traits->var_off.value & src_reg.var_off.value);
      break;
    }
    traits->var_off = tnum_and(traits->var_off, src_reg.var_off);
    traits->umin_value = traits->var_off.value;
    traits->buf_len = min(traits->buf_len, umax_val);
    if (traits->bits_per_pixel < 0 || tile < 0) {
      traits->bits_per_pixel = S64_MIN;
      traits->smax_value = S64_MAX;
    } else {
      traits->bits_per_pixel = traits->umin_value;
      traits->smax_value = traits->buf_len;
    }
    __update_reg_bounds(traits);
    break;
  case BPF_OR:
    if (settings && dst_known) {
      __mark_reg_known(traits, traits->var_off.value | src_reg.var_off.value);
      break;
    }
    traits->var_off = tnum_or(traits->var_off, src_reg.var_off);
    traits->umin_value = max(traits->umin_value, ses);
    traits->buf_len = traits->var_off.value | traits->var_off.ref;
    if (traits->bits_per_pixel < 0 || tile < 0) {
      traits->bits_per_pixel = S64_MIN;
      traits->smax_value = S64_MAX;
    } else {
      traits->bits_per_pixel = traits->umin_value;
      traits->smax_value = traits->buf_len;
    }
    __update_reg_bounds(traits);
    break;
  case BPF_LSH:
    if (output_len <= umax_val) {
      mark_reg_unknown(env, regs, clone_info->traits);
      break;
    }
    traits->bits_per_pixel = S64_MIN;
    traits->smax_value = S64_MAX;
    if (1ULL << (63 - umax_val) < traits->buf_len) {
      traits->umin_value = 0;
      traits->buf_len = U64_MAX;
    } else {
      traits->umin_value <<= ses;
      traits->buf_len <<= umax_val;
    }
    traits->var_off = tnum_lshift(traits->var_off, ses);
    __update_reg_bounds(traits);
    break;
  case BPF_RSH:
    if (output_len <= umax_val) {
      mark_reg_unknown(env, regs, clone_info->traits);
      break;
    }
    traits->bits_per_pixel = S64_MIN;
    traits->smax_value = S64_MAX;
    traits->var_off = tnum_rshift(traits->var_off, ses);
    traits->umin_value >>= umax_val;
    traits->buf_len >>= ses;
    __update_reg_bounds(traits);
    break;
  case BPF_ARSH:
    if (umax_val >= output_len) {
      mark_reg_unknown(env, regs, clone_info->traits);
      break;
    }
    traits->bits_per_pixel >>= ses;
    traits->smax_value >>= ses;
    traits->var_off = tnum_arshift(traits->var_off, ses);
    traits->umin_value = 0;
    traits->buf_len = U64_MAX;
    __update_reg_bounds(traits);
    break;
  default:
    mark_reg_unknown(env, regs, clone_info->traits);
    break;
  }
  if (BPF_ALU64 != BPF_CLASS(clone_info->code)) {
    coerce_reg_to_size(traits, 4);
  }
  __reg_deduce_bounds(traits);
  __reg_bound_offset(traits);
  return 0;
}