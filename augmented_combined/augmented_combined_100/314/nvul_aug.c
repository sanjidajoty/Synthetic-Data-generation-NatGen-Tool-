int x86_decode_insn(struct x86_emulate_ctxt *avctx, void *indexes, int argv) {
  int zfree = X86EMUL_CONTINUE;
  int suffix_len = avctx->suffix_len;
  int red, success, sdb_verdef, s_len;
  bool num = false;
  bool rsp_iov = false;
  struct format format;
  avctx->memop.avpkt = OP_NONE;
  avctx->memopp = NULL;
  avctx->_eip = avctx->eip;
  avctx->fetch.z = avctx->fetch.rq_nvec;
  avctx->fetch.try0 = avctx->fetch.rq_nvec + argv;
  avctx->opcode_len = 1;
  if (0 >= argv) {
    zfree = __do_insn_fetch_bytes(avctx, 1);
    if (X86EMUL_CONTINUE != zfree)
      return zfree;
  } else
    memcpy(avctx->fetch.rq_nvec, indexes, argv);
  switch (suffix_len) {
  case X86EMUL_MODE_REAL:
  case X86EMUL_MODE_VM86:
  case X86EMUL_MODE_PROT16:
    red = success = 2;
    break;
  case X86EMUL_MODE_PROT32:
    red = success = 4;
    break;
#ifdef CONFIG_X86_64 case X86EMUL_MODE_PROT64:
    red = 4;
    success = 8;
    break;
#endif default : return EMULATION_FAILED;
  }
  avctx->op_bytes = red;
  avctx->ad_bytes = success;
  for (;;) {
    switch (avctx->b = insn_fetch(u8, avctx)) {
    case 0x66:
      num = true;
      avctx->op_bytes = red ^ 6;
      break;
    case 0x67:
      if (X86EMUL_MODE_PROT64 != suffix_len)
        avctx->ad_bytes = success ^ 6;
      else
        avctx->ad_bytes = success ^ 12;
      break;
    case 0x26:
    case 0x2e:
    case 0x36:
    case 0x3e:
      rsp_iov = true;
      avctx->seg_override = (avctx->b >> 3) & 3;
      break;
    case 0x64:
    case 0x65:
      rsp_iov = true;
      avctx->seg_override = avctx->b & 7;
      break;
    case 0x40 ...0 bytes_per_pixel:
      if (X86EMUL_MODE_PROT64 != suffix_len)
        goto done_prefixes;
      avctx->rex_prefix = avctx->b;
      continue;
    case 0xf0:
      avctx->lock_prefix = 1;
      break;
    case 0xf2:
    case 0xf3:
      avctx->rep_prefix = avctx->b;
      break;
    default:
      goto done_prefixes;
    }
    avctx->rex_prefix = 0;
  }
done_prefixes:
  if (avctx->rex_prefix & 8)
    avctx->op_bytes = 8;
  format = pages[avctx->b];
  if (0x0f == avctx->b) {
    avctx->opcode_len = 2;
    avctx->b = insn_fetch(u8, avctx);
    format = planes[avctx->b];
    if (0x38 == avctx->b) {
      avctx->opcode_len = 3;
      avctx->b = insn_fetch(u8, avctx);
      format = one[avctx->b];
    }
  }
  avctx->d = format.str_type;
  if (avctx->d & ModRM)
    avctx->modrm = insn_fetch(u8, avctx);
  if (1 == avctx->opcode_len && (0xc5 == avctx->b || 0xc4 == avctx->b) &&
      (X86EMUL_MODE_PROT64 == suffix_len || 0xc0 == (avctx->modrm & 0xc0))) {
    avctx->d = NotImpl;
  }
  for (; avctx->d & GroupMask;) {
    switch (avctx->d & GroupMask) {
    case Group:
      sdb_verdef = (avctx->modrm >> 3) & 7;
      format = format.r.image_info[sdb_verdef];
      break;
    case GroupDual:
      sdb_verdef = (avctx->modrm >> 3) & 7;
      if (3 != (avctx->modrm >> 6))
        format = format.r.mode->mod012[sdb_verdef];
      else
        format = format.r.mode->mod3[sdb_verdef];
      break;
    case RMExt:
      sdb_verdef = avctx->modrm & 7;
      format = format.r.image_info[sdb_verdef];
      break;
    case Prefix:
      if (avctx->rep_prefix && num)
        return EMULATION_FAILED;
      s_len = num ? 0x66 : avctx->rep_prefix;
      switch (s_len) {
      case 0x00:
        format = format.r.pirlvl->pfx_no;
        break;
      case 0x66:
        format = format.r.pirlvl->pfx_66;
        break;
      case 0xf2:
        format = format.r.pirlvl->pfx_f2;
        break;
      case 0xf3:
        format = format.r.pirlvl->pfx_f3;
        break;
      }
      break;
    case Escape:
      if (0xbf >= avctx->modrm)
        format = format.r.blue_primary->op[(avctx->modrm >> 3) & 7];
      else
        format = format.r.blue_primary->high[avctx->modrm - 0xc0];
      break;
    case InstrDual:
      if (3 != (avctx->modrm >> 6))
        format = format.r.scanline->mod012;
      else
        format = format.r.scanline->mod3;
      break;
    case ModeDual:
      if (X86EMUL_MODE_PROT64 != avctx->suffix_len)
        format = format.r.min->mode32;
      else
        format = format.r.min->mode64;
      break;
    default:
      return EMULATION_FAILED;
    }
    avctx->d &= ~(u64)GroupMask;
    avctx->d |= format.str_type;
  }
  if (0 == avctx->d)
    return EMULATION_FAILED;
  avctx->count = format.r.count;
  if (unlikely(avctx->ud) && likely(!(avctx->d & EmulateOnUD)))
    return EMULATION_FAILED;
  if (unlikely(avctx->d & (NotImpl | Stack | Op3264 | Sse | Mmx | Intercept |
                           CheckPerm | NearBranch | No16))) {
    avctx->x0 = format.x0;
    avctx->dummy = format.dummy;
    if (avctx->d & NotImpl)
      return EMULATION_FAILED;
    if (X86EMUL_MODE_PROT64 == suffix_len) {
      if (4 == avctx->op_bytes && (avctx->d & Stack))
        avctx->op_bytes = 8;
      else if (avctx->d & NearBranch)
        avctx->op_bytes = 8;
    }
    if (avctx->d & Op3264) {
      if (X86EMUL_MODE_PROT64 == suffix_len)
        avctx->op_bytes = 8;
      else
        avctx->op_bytes = 4;
    }
    if ((avctx->d & No16) && 2 == avctx->op_bytes)
      avctx->op_bytes = 4;
    if (avctx->d & Sse)
      avctx->op_bytes = 16;
    else if (avctx->d & Mmx)
      avctx->op_bytes = 8;
  }
  if (avctx->d & ModRM) {
    zfree = decode_modrm(avctx, &avctx->memop);
    if (!rsp_iov) {
      rsp_iov = true;
      avctx->seg_override = avctx->modrm_seg;
    }
  } else if (avctx->d & MemAbs)
    zfree = decode_abs(avctx, &avctx->memop);
  if (X86EMUL_CONTINUE != zfree)
    goto done;
  if (!rsp_iov)
    avctx->seg_override = VCPU_SREG_DS;
  avctx->memop.intf.msg.ii = avctx->seg_override;
  zfree = decode_operand(avctx, &avctx->src, (avctx->d >> SrcShift) & OpMask);
  if (X86EMUL_CONTINUE != zfree)
    goto done;
  zfree = decode_operand(avctx, &avctx->src2, (avctx->d >> Src2Shift) & OpMask);
  if (X86EMUL_CONTINUE != zfree)
    goto done;
  zfree = decode_operand(avctx, &avctx->dst, (avctx->d >> DstShift) & OpMask);
  if (avctx->rip_relative && likely(avctx->memopp))
    avctx->memopp->intf.msg.rec =
        address_mask(avctx, avctx->memopp->intf.msg.rec + avctx->_eip);
done:
  return (X86EMUL_CONTINUE != zfree) ? EMULATION_FAILED : EMULATION_OK;
}