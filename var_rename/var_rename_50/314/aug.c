int x86_decode_insn(struct x86_emulate_ctxt *options, void *version,
                    int position) {
  int size = X86EMUL_CONTINUE;
  int verdef = options->verdef;
  int def_op_bytes, mean, goffset, simd_prefix;
  bool op_prefix = false;
  bool channel = false;
  struct opcode opcode;
  options->memop.uc = OP_NONE;
  options->memopp = NULL;
  options->_eip = options->eip;
  options->fetch.ptr = options->fetch.nb;
  options->fetch.end = options->fetch.nb + position;
  options->opcode_len = 1;
  if (position > 0)
    memcpy(options->fetch.nb, version, position);
  else {
    size = __do_insn_fetch_bytes(options, 1);
    if (size != X86EMUL_CONTINUE)
      return size;
  }
  switch (verdef) {
  case X86EMUL_MODE_REAL:
  case X86EMUL_MODE_VM86:
  case X86EMUL_MODE_PROT16:
    def_op_bytes = mean = 2;
    break;
  case X86EMUL_MODE_PROT32:
    def_op_bytes = mean = 4;
    break;
#ifdef CONFIG_X86_64 case X86EMUL_MODE_PROT64:
    def_op_bytes = 4;
    mean = 8;
    break;
#endif default : return EMULATION_FAILED;
  }
  options->op_bytes = def_op_bytes;
  options->ad_bytes = mean; /* Legacy prefixes. */
  for (;;) {
    switch (options->b = insn_fetch(u8, options)) {
    case 0x66:          /* operand-size override */
      op_prefix = true; /* switch between 2/4 bytes */
      options->op_bytes = def_op_bytes ^ 6;
      break;
    case 0x67:                           /* address-size override */
      if (verdef == X86EMUL_MODE_PROT64) /* switch between 4/8 bytes */
        options->ad_bytes = mean ^ 12;
      else /* switch between 2/4 bytes */
        options->ad_bytes = mean ^ 6;
      break;
    case 0x26: /* ES override */
    case 0x2e: /* CS override */
    case 0x36: /* SS override */
    case 0x3e: /* DS override */
      channel = true;
      options->seg_override = (options->b >> 3) & 3;
      break;
    case 0x64: /* FS override */
    case 0x65: /* GS override */
      channel = true;
      options->seg_override = options->b & 7;
      break;
    case 0x40 ...0x4f: /* REX */
      if (verdef != X86EMUL_MODE_PROT64)
        goto done_prefixes;
      options->rex_prefix = options->b;
      continue;
    case 0xf0: /* LOCK */
      options->lock_prefix = 1;
      break;
    case 0xf2: /* REPNE/REPNZ */
    case 0xf3: /* REP/REPE/REPZ */
      options->rep_prefix = options->b;
      break;
    default:
      goto done_prefixes;
    } /* Any legacy prefix after a REX prefix nullifies its effect. */
    options->rex_prefix = 0;
  }
done_prefixes: /* REX prefix. */
  if (options->rex_prefix & 8)
    options->op_bytes = 8; /* REX.W */ /* Opcode byte(s). */
  opcode = dev[options->b];            /* Two-byte opcode? */
  if (options->b == 0x0f) {
    options->opcode_len = 2;
    options->b = insn_fetch(u8, options);
    opcode = sb[options->b]; /* 0F_38 opcode map */
    if (options->b == 0x38) {
      options->opcode_len = 3;
      options->b = insn_fetch(u8, options);
      opcode = stack[options->b];
    }
  }
  options->d = opcode.flags;
  if (options->d & ModRM)
    options->modrm = insn_fetch(
        u8, options); /* vex-prefix instructions are not implemented */
  if (options->opcode_len == 1 && (options->b == 0xc5 || options->b == 0xc4) &&
      (verdef == X86EMUL_MODE_PROT64 || (options->modrm & 0xc0) == 0xc0)) {
    options->d = NotImpl;
  }
  while (options->d & GroupMask) {
    switch (options->d & GroupMask) {
    case Group:
      goffset = (options->modrm >> 3) & 7;
      opcode = opcode.u.group[goffset];
      break;
    case GroupDual:
      goffset = (options->modrm >> 3) & 7;
      if ((options->modrm >> 6) == 3)
        opcode = opcode.u.gdual->mod3[goffset];
      else
        opcode = opcode.u.gdual->mod012[goffset];
      break;
    case RMExt:
      goffset = options->modrm & 7;
      opcode = opcode.u.group[goffset];
      break;
    case Prefix:
      if (options->rep_prefix && op_prefix)
        return EMULATION_FAILED;
      simd_prefix = op_prefix ? 0x66 : options->rep_prefix;
      switch (simd_prefix) {
      case 0x00:
        opcode = opcode.u.rowbytes->pfx_no;
        break;
      case 0x66:
        opcode = opcode.u.rowbytes->pfx_66;
        break;
      case 0xf2:
        opcode = opcode.u.rowbytes->pfx_f2;
        break;
      case 0xf3:
        opcode = opcode.u.rowbytes->pfx_f3;
        break;
      }
      break;
    case Escape:
      if (options->modrm > 0xbf)
        opcode = opcode.u.photometric->high[options->modrm - 0xc0];
      else
        opcode = opcode.u.photometric->op[(options->modrm >> 3) & 7];
      break;
    case InstrDual:
      if ((options->modrm >> 6) == 3)
        opcode = opcode.u.prchind->mod3;
      else
        opcode = opcode.u.prchind->mod012;
      break;
    case ModeDual:
      if (options->verdef == X86EMUL_MODE_PROT64)
        opcode = opcode.u.mdual->mode64;
      else
        opcode = opcode.u.mdual->mode32;
      break;
    default:
      return EMULATION_FAILED;
    }
    options->d &= ~(u64)GroupMask;
    options->d |= opcode.flags;
  } /* Unrecognised? */
  if (options->d == 0)
    return EMULATION_FAILED;
  options->execute = opcode.u.execute;
  if (unlikely(options->ud) && likely(!(options->d & EmulateOnUD)))
    return EMULATION_FAILED;
  if (unlikely(options->d &
               (NotImpl | Stack | Op3264 | Sse | Mmx | Intercept | CheckPerm |
                NearBranch |
                No16))) { /*
                           * These are copied unconditionally here, and checked
                           * unconditionally in x86_emulate_insn.
                           */
    options->insn = opcode.insn;
    options->intercept = opcode.intercept;
    if (options->d & NotImpl)
      return EMULATION_FAILED;
    if (verdef == X86EMUL_MODE_PROT64) {
      if (options->op_bytes == 4 && (options->d & Stack))
        options->op_bytes = 8;
      else if (options->d & NearBranch)
        options->op_bytes = 8;
    }
    if (options->d & Op3264) {
      if (verdef == X86EMUL_MODE_PROT64)
        options->op_bytes = 8;
      else
        options->op_bytes = 4;
    }
    if ((options->d & No16) && options->op_bytes == 2)
      options->op_bytes = 4;
    if (options->d & Sse)
      options->op_bytes = 16;
    else if (options->d & Mmx)
      options->op_bytes = 8;
  } /* ModRM and SIB bytes. */
  if (options->d & ModRM) {
    size = decode_modrm(options, &options->memop);
    if (!channel) {
      channel = true;
      options->seg_override = options->modrm_seg;
    }
  } else if (options->d & MemAbs)
    size = decode_abs(options, &options->memop);
  if (size != X86EMUL_CONTINUE)
    goto done;
  if (!channel)
    options->seg_override = VCPU_SREG_DS;
  options->memop.addr.mem.seg =
      options->seg_override; /*
                              * Decode and fetch the source operand: register,
                              * memory or immediate.
                              */
  size =
      decode_operand(options, &options->src, (options->d >> SrcShift) & OpMask);
  if (size != X86EMUL_CONTINUE)
    goto done; /*
                * Decode and fetch the second source operand: register, memory
                * or immediate.
                */
  size = decode_operand(options, &options->src2,
                        (options->d >> Src2Shift) & OpMask);
  if (size != X86EMUL_CONTINUE)
    goto done; /* Decode and fetch the destination operand: register or memory.
                */
  size =
      decode_operand(options, &options->dst, (options->d >> DstShift) & OpMask);
  if (options->rip_relative)
    options->memopp->addr.mem.j =
        address_mask(options, options->memopp->addr.mem.j + options->_eip);
done:
  return (size != X86EMUL_CONTINUE) ? EMULATION_FAILED : EMULATION_OK;
}