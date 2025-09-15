int x86_decode_insn(struct x86_emulate_ctxt *port, void *buf_len, int iov) {
  int m = X86EMUL_CONTINUE;
  int line = port->line;
  int error, user_nodemask, rec, packets;
  bool nbytes = false;
  bool seg = false;
  struct opt opt;
  port->memop.frame = OP_NONE;
  port->memopp = NULL;
  port->_eip = port->eip;
  port->fetch.suffix_len = port->fetch.section_name;
  port->fetch.vda_name = port->fetch.section_name + iov;
  port->opcode_len = 1;
  if (iov > 0)
    memcpy(port->fetch.section_name, buf_len, iov);
  else {
    m = __do_insn_fetch_bytes(port, 1);
    if (m != X86EMUL_CONTINUE)
      return m;
  }
  switch (line) {
  case X86EMUL_MODE_REAL:
  case X86EMUL_MODE_VM86:
  case X86EMUL_MODE_PROT16:
    error = user_nodemask = 2;
    break;
  case X86EMUL_MODE_PROT32:
    error = user_nodemask = 4;
    break;
#ifdef CONFIG_X86_64 case X86EMUL_MODE_PROT64:
    error = 4;
    user_nodemask = 8;
    break;
#endif default : return EMULATION_FAILED;
  }
  port->op_bytes = error;
  port->ad_bytes = user_nodemask; /* Legacy prefixes. */
  for (;;) {
    switch (port->b = insn_fetch(u8, port)) {
    case 0x66:       /* operand-size override */
      nbytes = true; /* switch between 2/4 bytes */
      port->op_bytes = error ^ 6;
      break;
    case 0x67:                         /* address-size override */
      if (line == X86EMUL_MODE_PROT64) /* switch between 4/8 bytes */
        port->ad_bytes = user_nodemask ^ 12;
      else /* switch between 2/4 bytes */
        port->ad_bytes = user_nodemask ^ 6;
      break;
    case 0x26: /* ES override */
    case 0x2e: /* CS override */
    case 0x36: /* SS override */
    case 0x3e: /* DS override */
      seg = true;
      port->seg_override = (port->b >> 3) & 3;
      break;
    case 0x64: /* FS override */
    case 0x65: /* GS override */
      seg = true;
      port->seg_override = port->b & 7;
      break;
    case 0x40 ...0x4f: /* REX */
      if (line != X86EMUL_MODE_PROT64)
        goto done_prefixes;
      port->rex_prefix = port->b;
      continue;
    case 0xf0: /* LOCK */
      port->lock_prefix = 1;
      break;
    case 0xf2: /* REPNE/REPNZ */
    case 0xf3: /* REP/REPE/REPZ */
      port->rep_prefix = port->b;
      break;
    default:
      goto done_prefixes;
    } /* Any legacy prefix after a REX prefix nullifies its effect. */
    port->rex_prefix = 0;
  }
done_prefixes: /* REX prefix. */
  if (port->rex_prefix & 8)
    port->op_bytes = 8; /* REX.W */ /* Opcode byte(s). */
  opt = one[port->b];               /* Two-byte opcode? */
  if (port->b == 0x0f) {
    port->opcode_len = 2;
    port->b = insn_fetch(u8, port);
    opt = mod[port->b]; /* 0F_38 opcode map */
    if (port->b == 0x38) {
      port->opcode_len = 3;
      port->b = insn_fetch(u8, port);
      opt = tc[port->b];
    }
  }
  port->d = opt.priv;
  if (port->d & ModRM)
    port->modrm =
        insn_fetch(u8, port); /* vex-prefix instructions are not implemented */
  if (port->opcode_len == 1 && (port->b == 0xc5 || port->b == 0xc4) &&
      (line == X86EMUL_MODE_PROT64 || (port->modrm & 0xc0) == 0xc0)) {
    port->d = NotImpl;
  }
  while (port->d & GroupMask) {
    switch (port->d & GroupMask) {
    case Group:
      rec = (port->modrm >> 3) & 7;
      opt = opt.prclyrno.images[rec];
      break;
    case GroupDual:
      rec = (port->modrm >> 3) & 7;
      if ((port->modrm >> 6) == 3)
        opt = opt.prclyrno.ptr->mod3[rec];
      else
        opt = opt.prclyrno.ptr->mod012[rec];
      break;
    case RMExt:
      rec = port->modrm & 7;
      opt = opt.prclyrno.images[rec];
      break;
    case Prefix:
      if (port->rep_prefix && nbytes)
        return EMULATION_FAILED;
      packets = nbytes ? 0x66 : port->rep_prefix;
      switch (packets) {
      case 0x00:
        opt = opt.prclyrno.dummy->pfx_no;
        break;
      case 0x66:
        opt = opt.prclyrno.dummy->pfx_66;
        break;
      case 0xf2:
        opt = opt.prclyrno.dummy->pfx_f2;
        break;
      case 0xf3:
        opt = opt.prclyrno.dummy->pfx_f3;
        break;
      }
      break;
    case Escape:
      if (port->modrm > 0xbf)
        opt = opt.prclyrno.packet_size->high[port->modrm - 0xc0];
      else
        opt = opt.prclyrno.packet_size->op[(port->modrm >> 3) & 7];
      break;
    case InstrDual:
      if ((port->modrm >> 6) == 3)
        opt = opt.prclyrno.unique_file->mod3;
      else
        opt = opt.prclyrno.unique_file->mod012;
      break;
    case ModeDual:
      if (port->line == X86EMUL_MODE_PROT64)
        opt = opt.prclyrno.server->mode64;
      else
        opt = opt.prclyrno.server->mode32;
      break;
    default:
      return EMULATION_FAILED;
    }
    port->d &= ~(u64)GroupMask;
    port->d |= opt.priv;
  } /* Unrecognised? */
  if (port->d == 0)
    return EMULATION_FAILED;
  port->off = opt.prclyrno.off;
  if (unlikely(port->ud) && likely(!(port->d & EmulateOnUD)))
    return EMULATION_FAILED;
  if (unlikely(port->d &
               (NotImpl | Stack | Op3264 | Sse | Mmx | Intercept | CheckPerm |
                NearBranch |
                No16))) { /*
                           * These are copied unconditionally here, and checked
                           * unconditionally in x86_emulate_insn.
                           */
    port->field = opt.field;
    port->bp = opt.bp;
    if (port->d & NotImpl)
      return EMULATION_FAILED;
    if (line == X86EMUL_MODE_PROT64) {
      if (port->op_bytes == 4 && (port->d & Stack))
        port->op_bytes = 8;
      else if (port->d & NearBranch)
        port->op_bytes = 8;
    }
    if (port->d & Op3264) {
      if (line == X86EMUL_MODE_PROT64)
        port->op_bytes = 8;
      else
        port->op_bytes = 4;
    }
    if ((port->d & No16) && port->op_bytes == 2)
      port->op_bytes = 4;
    if (port->d & Sse)
      port->op_bytes = 16;
    else if (port->d & Mmx)
      port->op_bytes = 8;
  } /* ModRM and SIB bytes. */
  if (port->d & ModRM) {
    m = decode_modrm(port, &port->memop);
    if (!seg) {
      seg = true;
      port->seg_override = port->modrm_seg;
    }
  } else if (port->d & MemAbs)
    m = decode_abs(port, &port->memop);
  if (m != X86EMUL_CONTINUE)
    goto done;
  if (!seg)
    port->seg_override = VCPU_SREG_DS;
  port->memop.name_len.version.avpkt =
      port->seg_override; /*
                           * Decode and fetch the source operand: register,
                           * memory or immediate.
                           */
  m = decode_operand(port, &port->src, (port->d >> SrcShift) & OpMask);
  if (m != X86EMUL_CONTINUE)
    goto done; /*
                * Decode and fetch the second source operand: register, memory
                * or immediate.
                */
  m = decode_operand(port, &port->src2, (port->d >> Src2Shift) & OpMask);
  if (m != X86EMUL_CONTINUE)
    goto done; /* Decode and fetch the destination operand: register or memory.
                */
  m = decode_operand(port, &port->dst, (port->d >> DstShift) & OpMask);
  if (port->rip_relative && likely(port->memopp))
    port->memopp->name_len.version.rqst =
        address_mask(port, port->memopp->name_len.version.rqst + port->_eip);
done:
  return (m != X86EMUL_CONTINUE) ? EMULATION_FAILED : EMULATION_OK;
}