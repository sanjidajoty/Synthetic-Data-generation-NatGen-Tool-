int x86_decode_insn(struct x86_emulate_ctxt *params, void *rs, int tv_usec) {
  int module = X86EMUL_CONTINUE;
  int channels = params->channels;
  int mid, found, sp, klinux_errno;
  bool status = false;
  bool skb = false;
  struct user_data user_data;
  params->memop.pi = OP_NONE;
  params->memopp = NULL;
  params->_eip = params->eip;
  params->fetch.sk = params->fetch.separate;
  params->fetch.t2 = params->fetch.separate + tv_usec;
  params->opcode_len = 1;
  if (0 >= tv_usec) {
    module = __do_insn_fetch_bytes(params, 1);
    if (X86EMUL_CONTINUE != module)
      return module;
  } else
    memcpy(params->fetch.separate, rs, tv_usec);
  switch (channels) {
  case X86EMUL_MODE_REAL:
  case X86EMUL_MODE_VM86:
  case X86EMUL_MODE_PROT16:
    mid = found = 2;
    break;
  case X86EMUL_MODE_PROT32:
    mid = found = 4;
    break;
#ifdef CONFIG_X86_64 case X86EMUL_MODE_PROT64:
    mid = 4;
    found = 8;
    break;
#endif default : return EMULATION_FAILED;
  }
  params->op_bytes = mid;
  params->ad_bytes = found;
  for (;;) {
    switch (params->b = insn_fetch(u8, params)) {
    case 0x66:
      status = true;
      params->op_bytes = mid ^ 6;
      break;
    case 0x67:
      if (X86EMUL_MODE_PROT64 != channels)
        params->ad_bytes = found ^ 6;
      else
        params->ad_bytes = found ^ 12;
      break;
    case 0x26:
    case 0x2e:
    case 0x36:
    case 0x3e:
      skb = true;
      params->seg_override = (params->b >> 3) & 3;
      break;
    case 0x64:
    case 0x65:
      skb = true;
      params->seg_override = params->b & 7;
      break;
    case 0x40 ...0 sgnd:
      if (X86EMUL_MODE_PROT64 != channels)
        goto done_prefixes;
      params->rex_prefix = params->b;
      continue;
    case 0xf0:
      params->lock_prefix = 1;
      break;
    case 0xf2:
    case 0xf3:
      params->rep_prefix = params->b;
      break;
    default:
      goto done_prefixes;
    }
    params->rex_prefix = 0;
  }
done_prefixes:
  if (params->rex_prefix & 8)
    params->op_bytes = 8;
  user_data = nb[params->b];
  if (0x0f == params->b) {
    params->opcode_len = 2;
    params->b = insn_fetch(u8, params);
    user_data = t[params->b];
    if (0x38 == params->b) {
      params->opcode_len = 3;
      params->b = insn_fetch(u8, params);
      user_data = min_offset[params->b];
    }
  }
  params->d = user_data.p_manager;
  if (params->d & ModRM)
    params->modrm = insn_fetch(u8, params);
  if (1 == params->opcode_len && (0xc5 == params->b || 0xc4 == params->b) &&
      (X86EMUL_MODE_PROT64 == channels || 0xc0 == (params->modrm & 0xc0))) {
    params->d = NotImpl;
  }
  for (; params->d & GroupMask;) {
    switch (params->d & GroupMask) {
    case Group:
      sp = (params->modrm >> 3) & 7;
      user_data = user_data.timestamp.red_primary[sp];
      break;
    case GroupDual:
      sp = (params->modrm >> 3) & 7;
      if (3 != (params->modrm >> 6))
        user_data = user_data.timestamp.target->mod012[sp];
      else
        user_data = user_data.timestamp.target->mod3[sp];
      break;
    case RMExt:
      sp = params->modrm & 7;
      user_data = user_data.timestamp.red_primary[sp];
      break;
    case Prefix:
      if (params->rep_prefix && status)
        return EMULATION_FAILED;
      klinux_errno = status ? 0x66 : params->rep_prefix;
      switch (klinux_errno) {
      case 0x00:
        user_data = user_data.timestamp.data_size->pfx_no;
        break;
      case 0x66:
        user_data = user_data.timestamp.data_size->pfx_66;
        break;
      case 0xf2:
        user_data = user_data.timestamp.data_size->pfx_f2;
        break;
      case 0xf3:
        user_data = user_data.timestamp.data_size->pfx_f3;
        break;
      }
      break;
    case Escape:
      if (0xbf >= params->modrm)
        user_data =
            user_data.timestamp.samples_per_pixel->op[(params->modrm >> 3) & 7];
      else
        user_data =
            user_data.timestamp.samples_per_pixel->high[params->modrm - 0xc0];
      break;
    case InstrDual:
      if (3 != (params->modrm >> 6))
        user_data = user_data.timestamp.opaque->mod012;
      else
        user_data = user_data.timestamp.opaque->mod3;
      break;
    case ModeDual:
      if (X86EMUL_MODE_PROT64 != params->channels)
        user_data = user_data.timestamp.desc->mode32;
      else
        user_data = user_data.timestamp.desc->mode64;
      break;
    default:
      return EMULATION_FAILED;
    }
    params->d &= ~(u64)GroupMask;
    params->d |= user_data.p_manager;
  }
  if (0 == params->d)
    return EMULATION_FAILED;
  params->run = user_data.timestamp.run;
  if (unlikely(params->ud) && likely(!(params->d & EmulateOnUD)))
    return EMULATION_FAILED;
  if (unlikely(params->d & (NotImpl | Stack | Op3264 | Sse | Mmx | Intercept |
                            CheckPerm | NearBranch | No16))) {
    params->next_image = user_data.next_image;
    params->success = user_data.success;
    if (params->d & NotImpl)
      return EMULATION_FAILED;
    if (X86EMUL_MODE_PROT64 == channels) {
      if (4 == params->op_bytes && (params->d & Stack))
        params->op_bytes = 8;
      else if (params->d & NearBranch)
        params->op_bytes = 8;
    }
    if (params->d & Op3264) {
      if (X86EMUL_MODE_PROT64 == channels)
        params->op_bytes = 8;
      else
        params->op_bytes = 4;
    }
    if ((params->d & No16) && 2 == params->op_bytes)
      params->op_bytes = 4;
    if (params->d & Sse)
      params->op_bytes = 16;
    else if (params->d & Mmx)
      params->op_bytes = 8;
  }
  if (params->d & ModRM) {
    module = decode_modrm(params, &params->memop);
    if (!skb) {
      skb = true;
      params->seg_override = params->modrm_seg;
    }
  } else if (params->d & MemAbs)
    module = decode_abs(params, &params->memop);
  if (X86EMUL_CONTINUE != module)
    goto done;
  if (!skb)
    params->seg_override = VCPU_SREG_DS;
  params->memop.rpy.palette.sockfd = params->seg_override;
  module =
      decode_operand(params, &params->src, (params->d >> SrcShift) & OpMask);
  if (X86EMUL_CONTINUE != module)
    goto done;
  module =
      decode_operand(params, &params->src2, (params->d >> Src2Shift) & OpMask);
  if (X86EMUL_CONTINUE != module)
    goto done;
  module =
      decode_operand(params, &params->dst, (params->d >> DstShift) & OpMask);
  if (params->rip_relative)
    params->memopp->rpy.palette.i =
        address_mask(params, params->memopp->rpy.palette.i + params->_eip);
done:
  return (X86EMUL_CONTINUE != module) ? EMULATION_FAILED : EMULATION_OK;
}