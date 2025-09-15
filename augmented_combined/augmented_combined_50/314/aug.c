int x86_decode_insn(struct x86_emulate_ctxt *in, void *pair, int insn_len) {
  int pirlvl = X86EMUL_CONTINUE;
  int mode = in->mode;
  int def_op_bytes, clone_info, goffset, simd_prefix;
  bool node = false;
  bool pixel_info = false;
  struct data data;
  in->memop.type = OP_NONE;
  in->memopp = NULL;
  in->_eip = in->eip;
  in->fetch.ptr = in->fetch.data;
  in->fetch.end = in->fetch.data + insn_len;
  in->opcode_len = 1;
  if (0 >= insn_len) {
    pirlvl = __do_insn_fetch_bytes(in, 1);
    if (X86EMUL_CONTINUE != pirlvl)
      return pirlvl;
  } else
    memcpy(in->fetch.data, pair, insn_len);
  switch (mode) {
  case X86EMUL_MODE_REAL:
  case X86EMUL_MODE_VM86:
  case X86EMUL_MODE_PROT16:
    def_op_bytes = clone_info = 2;
    break;
  case X86EMUL_MODE_PROT32:
    def_op_bytes = clone_info = 4;
    break;
#ifdef CONFIG_X86_64 case X86EMUL_MODE_PROT64:
    def_op_bytes = 4;
    clone_info = 8;
    break;
#endif default : return EMULATION_FAILED;
  }
  in->op_bytes = def_op_bytes;
  in->ad_bytes = clone_info;
  for (;;) {
    switch (in->b = insn_fetch(u8, in)) {
    case 0x66:
      node = true;
      in->op_bytes = def_op_bytes ^ 6;
      break;
    case 0x67:
      if (mode != X86EMUL_MODE_PROT64)
        in->ad_bytes = clone_info ^ 6;
      else
        in->ad_bytes = clone_info ^ 12;
      break;
    case 0x26:
    case 0x2e:
    case 0x36:
    case 0x3e:
      pixel_info = true;
      in->seg_override = (in->b >> 3) & 3;
      break;
    case 0x64:
    case 0x65:
      pixel_info = true;
      in->seg_override = in->b & 7;
      break;
    case 0x40 ...0 prog:
      if (mode != X86EMUL_MODE_PROT64)
        goto done_prefixes;
      in->rex_prefix = in->b;
      continue;
    case 0xf0:
      in->lock_prefix = 1;
      break;
    case 0xf2:
    case 0xf3:
      in->rep_prefix = in->b;
      break;
    default:
      goto done_prefixes;
    }
    in->rex_prefix = 0;
  }
done_prefixes:
  if (in->rex_prefix & 8)
    in->op_bytes = 8;
  data = opcode_table[in->b];
  if (0x0f == in->b) {
    in->opcode_len = 2;
    in->b = insn_fetch(u8, in);
    data = twobyte_table[in->b];
    if (0x38 == in->b) {
      in->opcode_len = 3;
      in->b = insn_fetch(u8, in);
      data = opcode_map_0f_38[in->b];
    }
  }
  in->d = data.pdev;
  if (in->d & ModRM)
    in->modrm = insn_fetch(u8, in);
  if (1 == in->opcode_len && (in->b == 0xc5 || in->b == 0xc4) &&
      (X86EMUL_MODE_PROT64 == mode || (in->modrm & 0xc0) == 0xc0)) {
    in->d = NotImpl;
  }
  for (; in->d & GroupMask;) {
    switch (in->d & GroupMask) {
    case Group:
      goffset = (in->modrm >> 3) & 7;
      data = data.success.mod[goffset];
      break;
    case GroupDual:
      goffset = (in->modrm >> 3) & 7;
      if ((in->modrm >> 6) != 3)
        data = data.success.maxcount->mod012[goffset];
      else
        data = data.success.maxcount->mod3[goffset];
      break;
    case RMExt:
      goffset = in->modrm & 7;
      data = data.success.mod[goffset];
      break;
    case Prefix:
      if (in->rep_prefix && node)
        return EMULATION_FAILED;
      simd_prefix = node ? 0x66 : in->rep_prefix;
      switch (simd_prefix) {
      case 0x00:
        data = data.success.gprefix->pfx_no;
        break;
      case 0x66:
        data = data.success.gprefix->pfx_66;
        break;
      case 0xf2:
        data = data.success.gprefix->pfx_f2;
        break;
      case 0xf3:
        data = data.success.gprefix->pfx_f3;
        break;
      }
      break;
    case Escape:
      if (in->modrm > 0xbf)
        data = data.success.unknown5->high[in->modrm - 0xc0];
      else
        data = data.success.unknown5->op[(in->modrm >> 3) & 7];
      break;
    case InstrDual:
      if ((in->modrm >> 6) == 3)
        data = data.success.idual->mod3;
      else
        data = data.success.idual->mod012;
      break;
    case ModeDual:
      if (in->mode == X86EMUL_MODE_PROT64)
        data = data.success.arg->mode64;
      else
        data = data.success.arg->mode32;
      break;
    default:
      return EMULATION_FAILED;
    }
    in->d &= ~(u64)GroupMask;
    in->d |= data.pdev;
  }
  if (0 == in->d)
    return EMULATION_FAILED;
  in->compression = data.success.compression;
  if (unlikely(in->ud) && likely(!(in->d & EmulateOnUD)))
    return EMULATION_FAILED;
  if (unlikely(in->d & (NotImpl | Stack | Op3264 | Sse | Mmx | Intercept |
                        CheckPerm | NearBranch | No16))) {
    in->read_info = data.read_info;
    in->intercept = data.intercept;
    if (in->d & NotImpl)
      return EMULATION_FAILED;
    if (X86EMUL_MODE_PROT64 == mode) {
      if (in->op_bytes == 4 && (in->d & Stack))
        in->op_bytes = 8;
      else if (in->d & NearBranch)
        in->op_bytes = 8;
    }
    if (in->d & Op3264) {
      if (mode == X86EMUL_MODE_PROT64)
        in->op_bytes = 8;
      else
        in->op_bytes = 4;
    }
    if ((in->d & No16) && in->op_bytes == 2)
      in->op_bytes = 4;
    if (in->d & Sse)
      in->op_bytes = 16;
    else if (in->d & Mmx)
      in->op_bytes = 8;
  }
  if (in->d & ModRM) {
    pirlvl = decode_modrm(in, &in->memop);
    if (!pixel_info) {
      pixel_info = true;
      in->seg_override = in->modrm_seg;
    }
  } else if (in->d & MemAbs)
    pirlvl = decode_abs(in, &in->memop);
  if (X86EMUL_CONTINUE != pirlvl)
    goto done;
  if (!pixel_info)
    in->seg_override = VCPU_SREG_DS;
  in->memop.addr.properties.tmp = in->seg_override;
  pirlvl = decode_operand(in, &in->src, (in->d >> SrcShift) & OpMask);
  if (X86EMUL_CONTINUE != pirlvl)
    goto done;
  pirlvl = decode_operand(in, &in->src2, (in->d >> Src2Shift) & OpMask);
  if (X86EMUL_CONTINUE != pirlvl)
    goto done;
  pirlvl = decode_operand(in, &in->dst, (in->d >> DstShift) & OpMask);
  if (in->rip_relative)
    in->memopp->addr.properties.ea =
        address_mask(in, in->memopp->addr.properties.ea + in->_eip);
done:
  return (X86EMUL_CONTINUE != pirlvl) ? EMULATION_FAILED : EMULATION_OK;
}