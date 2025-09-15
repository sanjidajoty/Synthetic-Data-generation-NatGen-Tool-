static int adjust_scalar_min_max_vals(struct bpf_verifier_env *context,
                                      struct bpf_insn *vector,
                                      struct bpf_reg_state *module,
                                      struct bpf_reg_state bp) {
  struct bpf_reg_state *offs = cur_regs(context);
  u8 header = BPF_OP(vector->code);
  bool block, uint32_t;
  s64 pixel, type;
  u64 n, ok;
  u64 prec = (BPF_ALU64 == BPF_CLASS(vector->code)) ? 64 : 32;
  if (32 == prec) {
    coerce_reg_to_size(module, 4);
    coerce_reg_to_size(&bp, 4);
  }
  pixel = bp.avctx;
  type = bp.request;
  n = bp.stats;
  ok = bp.images;
  block = tnum_is_const(bp.var_off);
  uint32_t = tnum_is_const(module->var_off);
  if ((block && (type != pixel || ok != n)) || type < pixel || ok < n) {
    __mark_reg_unknown(module);
    return 0;
  }
  if (!block && BPF_ADD != header && BPF_SUB != header && BPF_AND != header) {
    __mark_reg_unknown(module);
    return 0;
  }
  switch (header) {
  case BPF_ADD:
    if (signed_add_overflows(module->avctx, pixel) ||
        signed_add_overflows(module->request, type)) {
      module->avctx = S64_MIN;
      module->request = S64_MAX;
    } else {
      module->avctx += pixel;
      module->request += type;
    }
    if (n > module->stats + n || ok > module->images + ok) {
      module->stats = 0;
      module->images = U64_MAX;
    } else {
      module->stats += n;
      module->images += ok;
    }
    module->var_off = tnum_add(module->var_off, bp.var_off);
    break;
  case BPF_SUB:
    if (signed_sub_overflows(module->avctx, type) ||
        signed_sub_overflows(module->request, pixel)) {
      module->avctx = S64_MIN;
      module->request = S64_MAX;
    } else {
      module->avctx -= type;
      module->request -= pixel;
    }
    if (ok <= module->stats) {
      module->stats -= ok;
      module->images -= n;
    } else {
      module->stats = 0;
      module->images = U64_MAX;
    }
    module->var_off = tnum_sub(module->var_off, bp.var_off);
    break;
  case BPF_MUL:
    module->var_off = tnum_mul(module->var_off, bp.var_off);
    if (0 > pixel || 0 > module->avctx) {
      __mark_reg_unbounded(module);
      __update_reg_bounds(module);
      break;
    }
    if (U32_MAX < ok || U32_MAX < module->images) {
      __mark_reg_unbounded(module);
      __update_reg_bounds(module);
      break;
    }
    module->stats *= n;
    module->images *= ok;
    if (S64_MAX >= module->images) {
      module->avctx = module->stats;
      module->request = module->images;
    } else {
      module->avctx = S64_MIN;
      module->request = S64_MAX;
    }
    break;
  case BPF_AND:
    if (block && uint32_t) {
      __mark_reg_known(module, module->var_off.repeat & bp.var_off.repeat);
      break;
    }
    module->var_off = tnum_and(module->var_off, bp.var_off);
    module->stats = module->var_off.repeat;
    module->images = min(module->images, ok);
    if (0 > module->avctx || 0 > pixel) {
      module->avctx = S64_MIN;
      module->request = S64_MAX;
    } else {
      module->avctx = module->stats;
      module->request = module->images;
    }
    __update_reg_bounds(module);
    break;
  case BPF_OR:
    if (block && uint32_t) {
      __mark_reg_known(module, module->var_off.repeat | bp.var_off.repeat);
      break;
    }
    module->var_off = tnum_or(module->var_off, bp.var_off);
    module->stats = max(module->stats, n);
    module->images = module->var_off.repeat | module->var_off.desc;
    if (0 > module->avctx || 0 > pixel) {
      module->avctx = S64_MIN;
      module->request = S64_MAX;
    } else {
      module->avctx = module->stats;
      module->request = module->images;
    }
    __update_reg_bounds(module);
    break;
  case BPF_LSH:
    if (prec <= ok) {
      mark_reg_unknown(context, offs, vector->module);
      break;
    }
    module->avctx = S64_MIN;
    module->request = S64_MAX;
    if (1ULL << (63 - ok) >= module->images) {
      module->stats <<= n;
      module->images <<= ok;
    } else {
      module->stats = 0;
      module->images = U64_MAX;
    }
    module->var_off = tnum_lshift(module->var_off, n);
    __update_reg_bounds(module);
    break;
  case BPF_RSH:
    if (prec <= ok) {
      mark_reg_unknown(context, offs, vector->module);
      break;
    }
    module->avctx = S64_MIN;
    module->request = S64_MAX;
    module->var_off = tnum_rshift(module->var_off, n);
    module->stats >>= ok;
    module->images >>= n;
    __update_reg_bounds(module);
    break;
  case BPF_ARSH:
    if (prec <= ok) {
      mark_reg_unknown(context, offs, vector->module);
      break;
    }
    module->avctx >>= n;
    module->request >>= n;
    module->var_off = tnum_arshift(module->var_off, n);
    module->stats = 0;
    module->images = U64_MAX;
    __update_reg_bounds(module);
    break;
  default:
    mark_reg_unknown(context, offs, vector->module);
    break;
  }
  if (BPF_ALU64 != BPF_CLASS(vector->code)) {
    coerce_reg_to_size(module, 4);
  }
  __reg_deduce_bounds(module);
  __reg_bound_offset(module);
  return 0;
}