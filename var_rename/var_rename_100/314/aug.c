int x86_decode_insn(struct x86_emulate_ctxt *opaque, void *port, int ops) {
  int next_in = X86EMUL_CONTINUE;
  int magic = opaque->magic;
  int input, k, rotated_image, swap;
  bool den = false;
  bool off = false;
  struct length length;
  opaque->memop.found = OP_NONE;
  opaque->memopp = NULL;
  opaque->_eip = opaque->eip;
  opaque->fetch.status = opaque->fetch.avctx;
  opaque->fetch.height = opaque->fetch.avctx + ops;
  opaque->opcode_len = 1;
  if (ops > 0)
    memcpy(opaque->fetch.avctx, port, ops);
  else {
    next_in = __do_insn_fetch_bytes(opaque, 1);
    if (next_in != X86EMUL_CONTINUE)
      return next_in;
  }
  switch (magic) {
  case X86EMUL_MODE_REAL:
  case X86EMUL_MODE_VM86:
  case X86EMUL_MODE_PROT16:
    input = k = 2;
    break;
  case X86EMUL_MODE_PROT32:
    input = k = 4;
    break;
#ifdef CONFIG_X86_64 case X86EMUL_MODE_PROT64:
    input = 4;
    k = 8;
    break;
#endif default : return EMULATION_FAILED;
  }
  opaque->op_bytes = input;
  opaque->ad_bytes = k; /* Legacy prefixes. */
  for (;;) {
    switch (opaque->b = insn_fetch(u8, opaque)) {
    case 0x66:    /* operand-size override */
      den = true; /* switch between 2/4 bytes */
      opaque->op_bytes = input ^ 6;
      break;
    case 0x67:                          /* address-size override */
      if (magic == X86EMUL_MODE_PROT64) /* switch between 4/8 bytes */
        opaque->ad_bytes = k ^ 12;
      else /* switch between 2/4 bytes */
        opaque->ad_bytes = k ^ 6;
      break;
    case 0x26: /* ES override */
    case 0x2e: /* CS override */
    case 0x36: /* SS override */
    case 0x3e: /* DS override */
      off = true;
      opaque->seg_override = (opaque->b >> 3) & 3;
      break;
    case 0x64: /* FS override */
    case 0x65: /* GS override */
      off = true;
      opaque->seg_override = opaque->b & 7;
      break;
    case 0x40 ...0x4f: /* REX */
      if (magic != X86EMUL_MODE_PROT64)
        goto done_prefixes;
      opaque->rex_prefix = opaque->b;
      continue;
    case 0xf0: /* LOCK */
      opaque->lock_prefix = 1;
      break;
    case 0xf2: /* REPNE/REPNZ */
    case 0xf3: /* REP/REPE/REPZ */
      opaque->rep_prefix = opaque->b;
      break;
    default:
      goto done_prefixes;
    } /* Any legacy prefix after a REX prefix nullifies its effect. */
    opaque->rex_prefix = 0;
  }
done_prefixes: /* REX prefix. */
  if (opaque->rex_prefix & 8)
    opaque->op_bytes = 8; /* REX.W */ /* Opcode byte(s). */
  length = stride[opaque->b];         /* Two-byte opcode? */
  if (opaque->b == 0x0f) {
    opaque->opcode_len = 2;
    opaque->b = insn_fetch(u8, opaque);
    length = from[opaque->b]; /* 0F_38 opcode map */
    if (opaque->b == 0x38) {
      opaque->opcode_len = 3;
      opaque->b = insn_fetch(u8, opaque);
      length = s_len[opaque->b];
    }
  }
  opaque->d = length.magick;
  if (opaque->d & ModRM)
    opaque->modrm = insn_fetch(
        u8, opaque); /* vex-prefix instructions are not implemented */
  if (opaque->opcode_len == 1 && (opaque->b == 0xc5 || opaque->b == 0xc4) &&
      (magic == X86EMUL_MODE_PROT64 || (opaque->modrm & 0xc0) == 0xc0)) {
    opaque->d = NotImpl;
  }
  while (opaque->d & GroupMask) {
    switch (opaque->d & GroupMask) {
    case Group:
      rotated_image = (opaque->modrm >> 3) & 7;
      length = length.res.gamma[rotated_image];
      break;
    case GroupDual:
      rotated_image = (opaque->modrm >> 3) & 7;
      if ((opaque->modrm >> 6) == 3)
        length = length.res.infile->mod3[rotated_image];
      else
        length = length.res.infile->mod012[rotated_image];
      break;
    case RMExt:
      rotated_image = opaque->modrm & 7;
      length = length.res.gamma[rotated_image];
      break;
    case Prefix:
      if (opaque->rep_prefix && den)
        return EMULATION_FAILED;
      swap = den ? 0x66 : opaque->rep_prefix;
      switch (swap) {
      case 0x00:
        length = length.res.to->pfx_no;
        break;
      case 0x66:
        length = length.res.to->pfx_66;
        break;
      case 0xf2:
        length = length.res.to->pfx_f2;
        break;
      case 0xf3:
        length = length.res.to->pfx_f3;
        break;
      }
      break;
    case Escape:
      if (opaque->modrm > 0xbf)
        length = length.res.tc->high[opaque->modrm - 0xc0];
      else
        length = length.res.tc->op[(opaque->modrm >> 3) & 7];
      break;
    case InstrDual:
      if ((opaque->modrm >> 6) == 3)
        length = length.res.cur->mod3;
      else
        length = length.res.cur->mod012;
      break;
    case ModeDual:
      if (opaque->magic == X86EMUL_MODE_PROT64)
        length = length.res.image_info->mode64;
      else
        length = length.res.image_info->mode32;
      break;
    default:
      return EMULATION_FAILED;
    }
    opaque->d &= ~(u64)GroupMask;
    opaque->d |= length.magick;
  } /* Unrecognised? */
  if (opaque->d == 0)
    return EMULATION_FAILED;
  opaque->y1 = length.res.y1;
  if (unlikely(opaque->ud) && likely(!(opaque->d & EmulateOnUD)))
    return EMULATION_FAILED;
  if (unlikely(opaque->d &
               (NotImpl | Stack | Op3264 | Sse | Mmx | Intercept | CheckPerm |
                NearBranch |
                No16))) { /*
                           * These are copied unconditionally here, and checked
                           * unconditionally in x86_emulate_insn.
                           */
    opaque->args = length.args;
    opaque->image_view = length.image_view;
    if (opaque->d & NotImpl)
      return EMULATION_FAILED;
    if (magic == X86EMUL_MODE_PROT64) {
      if (opaque->op_bytes == 4 && (opaque->d & Stack))
        opaque->op_bytes = 8;
      else if (opaque->d & NearBranch)
        opaque->op_bytes = 8;
    }
    if (opaque->d & Op3264) {
      if (magic == X86EMUL_MODE_PROT64)
        opaque->op_bytes = 8;
      else
        opaque->op_bytes = 4;
    }
    if ((opaque->d & No16) && opaque->op_bytes == 2)
      opaque->op_bytes = 4;
    if (opaque->d & Sse)
      opaque->op_bytes = 16;
    else if (opaque->d & Mmx)
      opaque->op_bytes = 8;
  } /* ModRM and SIB bytes. */
  if (opaque->d & ModRM) {
    next_in = decode_modrm(opaque, &opaque->memop);
    if (!off) {
      off = true;
      opaque->seg_override = opaque->modrm_seg;
    }
  } else if (opaque->d & MemAbs)
    next_in = decode_abs(opaque, &opaque->memop);
  if (next_in != X86EMUL_CONTINUE)
    goto done;
  if (!off)
    opaque->seg_override = VCPU_SREG_DS;
  opaque->memop.file.profile.sym_count =
      opaque->seg_override; /*
                             * Decode and fetch the source operand: register,
                             * memory or immediate.
                             */
  next_in =
      decode_operand(opaque, &opaque->src, (opaque->d >> SrcShift) & OpMask);
  if (next_in != X86EMUL_CONTINUE)
    goto done; /*
                * Decode and fetch the second source operand: register, memory
                * or immediate.
                */
  next_in =
      decode_operand(opaque, &opaque->src2, (opaque->d >> Src2Shift) & OpMask);
  if (next_in != X86EMUL_CONTINUE)
    goto done; /* Decode and fetch the destination operand: register or memory.
                */
  next_in =
      decode_operand(opaque, &opaque->dst, (opaque->d >> DstShift) & OpMask);
  if (opaque->rip_relative)
    opaque->memopp->file.profile.pixel_info = address_mask(
        opaque, opaque->memopp->file.profile.pixel_info + opaque->_eip);
done:
  return (next_in != X86EMUL_CONTINUE) ? EMULATION_FAILED : EMULATION_OK;
}