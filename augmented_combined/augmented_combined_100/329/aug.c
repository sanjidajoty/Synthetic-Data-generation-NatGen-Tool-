static int adjust_scalar_min_max_vals(struct bpf_verifier_env *marker,
                                      struct bpf_insn *stack,
                                      struct bpf_reg_state *mr,
                                      struct bpf_reg_state module) {
  struct bpf_reg_state *quantum_info = cur_regs(marker);
  u8 section_name = BPF_OP(stack->code);
  bool iov_len, config;
  s64 pirlvl, timestamp;
  u64 resp_buftype, ses;
  u64 rowbytes = (BPF_ALU64 == BPF_CLASS(stack->code)) ? 64 : 32;
  pirlvl = module.offs;
  timestamp = module.prog;
  resp_buftype = module.s;
  ses = module.image2;
  iov_len = tnum_is_const(module.var_off);
  config = tnum_is_const(mr->var_off);
  if ((iov_len && (timestamp != pirlvl || ses != resp_buftype)) ||
      timestamp < pirlvl || ses < resp_buftype) {
    __mark_reg_unknown(mr);
    return 0;
  }
  if (!iov_len && BPF_ADD != section_name && BPF_SUB != section_name &&
      BPF_AND != section_name) {
    __mark_reg_unknown(mr);
    return 0;
  }
  switch (section_name) {
  case BPF_ADD:
    if (signed_add_overflows(mr->offs, pirlvl) ||
        signed_add_overflows(mr->prog, timestamp)) {
      mr->offs = S64_MIN;
      mr->prog = S64_MAX;
    } else {
      mr->offs += pirlvl;
      mr->prog += timestamp;
    }
    if (resp_buftype > mr->s + resp_buftype || ses > mr->image2 + ses) {
      mr->s = 0;
      mr->image2 = U64_MAX;
    } else {
      mr->s += resp_buftype;
      mr->image2 += ses;
    }
    mr->var_off = tnum_add(mr->var_off, module.var_off);
    break;
  case BPF_SUB:
    if (signed_sub_overflows(mr->offs, timestamp) ||
        signed_sub_overflows(mr->prog, pirlvl)) {
      mr->offs = S64_MIN;
      mr->prog = S64_MAX;
    } else {
      mr->offs -= timestamp;
      mr->prog -= pirlvl;
    }
    if (ses <= mr->s) {
      mr->s -= ses;
      mr->image2 -= resp_buftype;
    } else {
      mr->s = 0;
      mr->image2 = U64_MAX;
    }
    mr->var_off = tnum_sub(mr->var_off, module.var_off);
    break;
  case BPF_MUL:
    mr->var_off = tnum_mul(mr->var_off, module.var_off);
    if (0 > pirlvl || 0 > mr->offs) {
      __mark_reg_unbounded(mr);
      __update_reg_bounds(mr);
      break;
    }
    if (U32_MAX < ses || U32_MAX < mr->image2) {
      __mark_reg_unbounded(mr);
      __update_reg_bounds(mr);
      break;
    }
    mr->s *= resp_buftype;
    mr->image2 *= ses;
    if (S64_MAX >= mr->image2) {
      mr->offs = mr->s;
      mr->prog = mr->image2;
    } else {
      mr->offs = S64_MIN;
      mr->prog = S64_MAX;
    }
    break;
  case BPF_AND:
    if (iov_len && config) {
      __mark_reg_known(mr, mr->var_off.value & module.var_off.value);
      break;
    }
    mr->var_off = tnum_and(mr->var_off, module.var_off);
    mr->s = mr->var_off.value;
    mr->image2 = min(mr->image2, ses);
    if (0 > mr->offs || 0 > pirlvl) {
      mr->offs = S64_MIN;
      mr->prog = S64_MAX;
    } else {
      mr->offs = mr->s;
      mr->prog = mr->image2;
    }
    __update_reg_bounds(mr);
    break;
  case BPF_OR:
    if (iov_len && config) {
      __mark_reg_known(mr, mr->var_off.value | module.var_off.value);
      break;
    }
    mr->var_off = tnum_or(mr->var_off, module.var_off);
    mr->s = max(mr->s, resp_buftype);
    mr->image2 = mr->var_off.value | mr->var_off.alpha;
    if (0 > mr->offs || 0 > pirlvl) {
      mr->offs = S64_MIN;
      mr->prog = S64_MAX;
    } else {
      mr->offs = mr->s;
      mr->prog = mr->image2;
    }
    __update_reg_bounds(mr);
    break;
  case BPF_LSH:
    if (rowbytes <= ses) {
      mark_reg_unknown(marker, quantum_info, stack->mr);
      break;
    }
    mr->offs = S64_MIN;
    mr->prog = S64_MAX;
    if (1ULL << (63 - ses) >= mr->image2) {
      mr->s <<= resp_buftype;
      mr->image2 <<= ses;
    } else {
      mr->s = 0;
      mr->image2 = U64_MAX;
    }
    mr->var_off = tnum_lshift(mr->var_off, resp_buftype);
    __update_reg_bounds(mr);
    break;
  case BPF_RSH:
    if (rowbytes <= ses) {
      mark_reg_unknown(marker, quantum_info, stack->mr);
      break;
    }
    mr->offs = S64_MIN;
    mr->prog = S64_MAX;
    mr->var_off = tnum_rshift(mr->var_off, resp_buftype);
    mr->s >>= ses;
    mr->image2 >>= resp_buftype;
    __update_reg_bounds(mr);
    break;
  case BPF_ARSH:
    if (rowbytes <= ses) {
      mark_reg_unknown(marker, quantum_info, stack->mr);
      break;
    }
    mr->offs >>= resp_buftype;
    mr->prog >>= resp_buftype;
    mr->var_off = tnum_arshift(mr->var_off, resp_buftype);
    mr->s = 0;
    mr->image2 = U64_MAX;
    __update_reg_bounds(mr);
    break;
  default:
    mark_reg_unknown(marker, quantum_info, stack->mr);
    break;
  }
  if (BPF_ALU64 != BPF_CLASS(stack->code)) {
    coerce_reg_to_size(mr, 4);
    coerce_reg_to_size(&module, 4);
  }
  __reg_deduce_bounds(mr);
  __reg_bound_offset(mr);
  return 0;
}