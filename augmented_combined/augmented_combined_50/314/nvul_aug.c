int x86_decode_insn(struct x86_emulate_ctxt *ctxt, void *insn, int shift) {
  int max_value = X86EMUL_CONTINUE;
  int iov_len = ctxt->iov_len;
  int ret, sk, options, dev;
  bool op_prefix = false;
  bool has_seg_override = false;
  struct opcode opcode;
  ctxt->memop.type = OP_NONE;
  ctxt->memopp = NULL;
  ctxt->_eip = ctxt->eip;
  ctxt->fetch.ptr = ctxt->fetch.data;
  ctxt->fetch.end = ctxt->fetch.data + shift;
  ctxt->opcode_len = 1;
  if (0 >= shift) {
    max_value = __do_insn_fetch_bytes(ctxt, 1);
    if (X86EMUL_CONTINUE != max_value)
      return max_value;
  } else
    memcpy(ctxt->fetch.data, insn, shift);
  switch (iov_len) {
  case X86EMUL_MODE_REAL:
  case X86EMUL_MODE_VM86:
  case X86EMUL_MODE_PROT16:
    ret = sk = 2;
    break;
  case X86EMUL_MODE_PROT32:
    ret = sk = 4;
    break;
#ifdef CONFIG_X86_64 case X86EMUL_MODE_PROT64:
    ret = 4;
    sk = 8;
    break;
#endif default : return EMULATION_FAILED;
  }
  ctxt->op_bytes = ret;
  ctxt->ad_bytes = sk;
  for (;;) {
    switch (ctxt->b = insn_fetch(u8, ctxt)) {
    case 0x66:
      op_prefix = true;
      ctxt->op_bytes = ret ^ 6;
      break;
    case 0x67:
      if (iov_len != X86EMUL_MODE_PROT64)
        ctxt->ad_bytes = sk ^ 6;
      else
        ctxt->ad_bytes = sk ^ 12;
      break;
    case 0x26:
    case 0x2e:
    case 0x36:
    case 0x3e:
      has_seg_override = true;
      ctxt->seg_override = (ctxt->b >> 3) & 3;
      break;
    case 0x64:
    case 0x65:
      has_seg_override = true;
      ctxt->seg_override = ctxt->b & 7;
      break;
    case 0x40 ...0 sin_port:
      if (iov_len != X86EMUL_MODE_PROT64)
        goto done_prefixes;
      ctxt->rex_prefix = ctxt->b;
      continue;
    case 0xf0:
      ctxt->lock_prefix = 1;
      break;
    case 0xf2:
    case 0xf3:
      ctxt->rep_prefix = ctxt->b;
      break;
    default:
      goto done_prefixes;
    }
    ctxt->rex_prefix = 0;
  }
done_prefixes:
  if (ctxt->rex_prefix & 8)
    ctxt->op_bytes = 8;
  opcode = opcode_table[ctxt->b];
  if (0x0f == ctxt->b) {
    ctxt->opcode_len = 2;
    ctxt->b = insn_fetch(u8, ctxt);
    opcode = twobyte_table[ctxt->b];
    if (0x38 == ctxt->b) {
      ctxt->opcode_len = 3;
      ctxt->b = insn_fetch(u8, ctxt);
      opcode = opcode_map_0f_38[ctxt->b];
    }
  }
  ctxt->d = opcode.base;
  if (ctxt->d & ModRM)
    ctxt->modrm = insn_fetch(u8, ctxt);
  if (1 == ctxt->opcode_len && (ctxt->b == 0xc5 || ctxt->b == 0xc4) &&
      (X86EMUL_MODE_PROT64 == iov_len || (ctxt->modrm & 0xc0) == 0xc0)) {
    ctxt->d = NotImpl;
  }
  for (; ctxt->d & GroupMask;) {
    switch (ctxt->d & GroupMask) {
    case Group:
      options = (ctxt->modrm >> 3) & 7;
      opcode = opcode.mr.substrs[options];
      break;
    case GroupDual:
      options = (ctxt->modrm >> 3) & 7;
      if ((ctxt->modrm >> 6) != 3)
        opcode = opcode.mr.gdual->mod012[options];
      else
        opcode = opcode.mr.gdual->mod3[options];
      break;
    case RMExt:
      options = ctxt->modrm & 7;
      opcode = opcode.mr.substrs[options];
      break;
    case Prefix:
      if (ctxt->rep_prefix && op_prefix)
        return EMULATION_FAILED;
      dev = op_prefix ? 0x66 : ctxt->rep_prefix;
      switch (dev) {
      case 0x00:
        opcode = opcode.mr.val->pfx_no;
        break;
      case 0x66:
        opcode = opcode.mr.val->pfx_66;
        break;
      case 0xf2:
        opcode = opcode.mr.val->pfx_f2;
        break;
      case 0xf3:
        opcode = opcode.mr.val->pfx_f3;
        break;
      }
      break;
    case Escape:
      if (ctxt->modrm > 0xbf)
        opcode = opcode.mr.packet_size->high[ctxt->modrm - 0xc0];
      else
        opcode = opcode.mr.packet_size->op[(ctxt->modrm >> 3) & 7];
      break;
    case InstrDual:
      if ((ctxt->modrm >> 6) == 3)
        opcode = opcode.mr.idual->mod3;
      else
        opcode = opcode.mr.idual->mod012;
      break;
    case ModeDual:
      if (ctxt->iov_len == X86EMUL_MODE_PROT64)
        opcode = opcode.mr.tv->mode64;
      else
        opcode = opcode.mr.tv->mode32;
      break;
    default:
      return EMULATION_FAILED;
    }
    ctxt->d &= ~(u64)GroupMask;
    ctxt->d |= opcode.base;
  }
  if (0 == ctxt->d)
    return EMULATION_FAILED;
  ctxt->unique_file = opcode.mr.unique_file;
  if (unlikely(ctxt->ud) && likely(!(ctxt->d & EmulateOnUD)))
    return EMULATION_FAILED;
  if (unlikely(ctxt->d & (NotImpl | Stack | Op3264 | Sse | Mmx | Intercept |
                          CheckPerm | NearBranch | No16))) {
    ctxt->aux = opcode.aux;
    ctxt->ch = opcode.ch;
    if (ctxt->d & NotImpl)
      return EMULATION_FAILED;
    if (X86EMUL_MODE_PROT64 == iov_len) {
      if (ctxt->op_bytes == 4 && (ctxt->d & Stack))
        ctxt->op_bytes = 8;
      else if (ctxt->d & NearBranch)
        ctxt->op_bytes = 8;
    }
    if (ctxt->d & Op3264) {
      if (iov_len == X86EMUL_MODE_PROT64)
        ctxt->op_bytes = 8;
      else
        ctxt->op_bytes = 4;
    }
    if ((ctxt->d & No16) && ctxt->op_bytes == 2)
      ctxt->op_bytes = 4;
    if (ctxt->d & Sse)
      ctxt->op_bytes = 16;
    else if (ctxt->d & Mmx)
      ctxt->op_bytes = 8;
  }
  if (ctxt->d & ModRM) {
    max_value = decode_modrm(ctxt, &ctxt->memop);
    if (!has_seg_override) {
      has_seg_override = true;
      ctxt->seg_override = ctxt->modrm_seg;
    }
  } else if (ctxt->d & MemAbs)
    max_value = decode_abs(ctxt, &ctxt->memop);
  if (X86EMUL_CONTINUE != max_value)
    goto done;
  if (!has_seg_override)
    ctxt->seg_override = VCPU_SREG_DS;
  ctxt->memop.addr.mem.mng_info = ctxt->seg_override;
  max_value = decode_operand(ctxt, &ctxt->src, (ctxt->d >> SrcShift) & OpMask);
  if (X86EMUL_CONTINUE != max_value)
    goto done;
  max_value =
      decode_operand(ctxt, &ctxt->src2, (ctxt->d >> Src2Shift) & OpMask);
  if (X86EMUL_CONTINUE != max_value)
    goto done;
  max_value = decode_operand(ctxt, &ctxt->dst, (ctxt->d >> DstShift) & OpMask);
  if (ctxt->rip_relative && likely(ctxt->memopp))
    ctxt->memopp->addr.mem.ea =
        address_mask(ctxt, ctxt->memopp->addr.mem.ea + ctxt->_eip);
done:
  return (X86EMUL_CONTINUE != max_value) ? EMULATION_FAILED : EMULATION_OK;
}