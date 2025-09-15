int x86_decode_insn(struct x86_emulate_ctxt *namelen, void *samples_per_pixel,
                    int sign) {
  int rc = X86EMUL_CONTINUE;
  int mode = namelen->mode;
  int pi, def_ad_bytes, goffset, simd_prefix;
  bool vda_next = false;
  bool width = false;
  struct af af;
  namelen->memop.rq_iov = OP_NONE;
  namelen->memopp = NULL;
  namelen->_eip = namelen->eip;
  namelen->fetch.num = namelen->fetch.port;
  namelen->fetch.end = namelen->fetch.port + sign;
  namelen->opcode_len = 1;
  if (sign > 0)
    memcpy(namelen->fetch.port, samples_per_pixel, sign);
  else {
    rc = __do_insn_fetch_bytes(namelen, 1);
    if (rc != X86EMUL_CONTINUE)
      return rc;
  }
  switch (mode) {
  case X86EMUL_MODE_REAL:
  case X86EMUL_MODE_VM86:
  case X86EMUL_MODE_PROT16:
    pi = def_ad_bytes = 2;
    break;
  case X86EMUL_MODE_PROT32:
    pi = def_ad_bytes = 4;
    break;
#ifdef CONFIG_X86_64 case X86EMUL_MODE_PROT64:
    pi = 4;
    def_ad_bytes = 8;
    break;
#endif default : return EMULATION_FAILED;
  }
  namelen->op_bytes = pi;
  namelen->ad_bytes = def_ad_bytes; /* Legacy prefixes. */
  for (;;) {
    switch (namelen->b = insn_fetch(u8, namelen)) {
    case 0x66:         /* operand-size override */
      vda_next = true; /* switch between 2/4 bytes */
      namelen->op_bytes = pi ^ 6;
      break;
    case 0x67:                         /* address-size override */
      if (mode == X86EMUL_MODE_PROT64) /* switch between 4/8 bytes */
        namelen->ad_bytes = def_ad_bytes ^ 12;
      else /* switch between 2/4 bytes */
        namelen->ad_bytes = def_ad_bytes ^ 6;
      break;
    case 0x26: /* ES override */
    case 0x2e: /* CS override */
    case 0x36: /* SS override */
    case 0x3e: /* DS override */
      width = true;
      namelen->seg_override = (namelen->b >> 3) & 3;
      break;
    case 0x64: /* FS override */
    case 0x65: /* GS override */
      width = true;
      namelen->seg_override = namelen->b & 7;
      break;
    case 0x40 ...0x4f: /* REX */
      if (mode != X86EMUL_MODE_PROT64)
        goto done_prefixes;
      namelen->rex_prefix = namelen->b;
      continue;
    case 0xf0: /* LOCK */
      namelen->lock_prefix = 1;
      break;
    case 0xf2: /* REPNE/REPNZ */
    case 0xf3: /* REP/REPE/REPZ */
      namelen->rep_prefix = namelen->b;
      break;
    default:
      goto done_prefixes;
    } /* Any legacy prefix after a REX prefix nullifies its effect. */
    namelen->rex_prefix = 0;
  }
done_prefixes: /* REX prefix. */
  if (namelen->rex_prefix & 8)
    namelen->op_bytes = 8; /* REX.W */ /* Opcode byte(s). */
  af = expr[namelen->b];               /* Two-byte opcode? */
  if (namelen->b == 0x0f) {
    namelen->opcode_len = 2;
    namelen->b = insn_fetch(u8, namelen);
    af = rsp[namelen->b]; /* 0F_38 opcode map */
    if (namelen->b == 0x38) {
      namelen->opcode_len = 3;
      namelen->b = insn_fetch(u8, namelen);
      af = csum[namelen->b];
    }
  }
  namelen->d = af.flags;
  if (namelen->d & ModRM)
    namelen->modrm = insn_fetch(
        u8, namelen); /* vex-prefix instructions are not implemented */
  if (namelen->opcode_len == 1 && (namelen->b == 0xc5 || namelen->b == 0xc4) &&
      (mode == X86EMUL_MODE_PROT64 || (namelen->modrm & 0xc0) == 0xc0)) {
    namelen->d = NotImpl;
  }
  while (namelen->d & GroupMask) {
    switch (namelen->d & GroupMask) {
    case Group:
      goffset = (namelen->modrm >> 3) & 7;
      af = af.pat.group[goffset];
      break;
    case GroupDual:
      goffset = (namelen->modrm >> 3) & 7;
      if ((namelen->modrm >> 6) == 3)
        af = af.pat.gdual->mod3[goffset];
      else
        af = af.pat.gdual->mod012[goffset];
      break;
    case RMExt:
      goffset = namelen->modrm & 7;
      af = af.pat.group[goffset];
      break;
    case Prefix:
      if (namelen->rep_prefix && vda_next)
        return EMULATION_FAILED;
      simd_prefix = vda_next ? 0x66 : namelen->rep_prefix;
      switch (simd_prefix) {
      case 0x00:
        af = af.pat.gprefix->pfx_no;
        break;
      case 0x66:
        af = af.pat.gprefix->pfx_66;
        break;
      case 0xf2:
        af = af.pat.gprefix->pfx_f2;
        break;
      case 0xf3:
        af = af.pat.gprefix->pfx_f3;
        break;
      }
      break;
    case Escape:
      if (namelen->modrm > 0xbf)
        af = af.pat.esc->high[namelen->modrm - 0xc0];
      else
        af = af.pat.esc->op[(namelen->modrm >> 3) & 7];
      break;
    case InstrDual:
      if ((namelen->modrm >> 6) == 3)
        af = af.pat.idual->mod3;
      else
        af = af.pat.idual->mod012;
      break;
    case ModeDual:
      if (namelen->mode == X86EMUL_MODE_PROT64)
        af = af.pat.mdual->mode64;
      else
        af = af.pat.mdual->mode32;
      break;
    default:
      return EMULATION_FAILED;
    }
    namelen->d &= ~(u64)GroupMask;
    namelen->d |= af.flags;
  } /* Unrecognised? */
  if (namelen->d == 0)
    return EMULATION_FAILED;
  namelen->execute = af.pat.execute;
  if (unlikely(namelen->ud) && likely(!(namelen->d & EmulateOnUD)))
    return EMULATION_FAILED;
  if (unlikely(namelen->d &
               (NotImpl | Stack | Op3264 | Sse | Mmx | Intercept | CheckPerm |
                NearBranch |
                No16))) { /*
                           * These are copied unconditionally here, and checked
                           * unconditionally in x86_emulate_insn.
                           */
    namelen->check_perm = af.check_perm;
    namelen->intercept = af.intercept;
    if (namelen->d & NotImpl)
      return EMULATION_FAILED;
    if (mode == X86EMUL_MODE_PROT64) {
      if (namelen->op_bytes == 4 && (namelen->d & Stack))
        namelen->op_bytes = 8;
      else if (namelen->d & NearBranch)
        namelen->op_bytes = 8;
    }
    if (namelen->d & Op3264) {
      if (mode == X86EMUL_MODE_PROT64)
        namelen->op_bytes = 8;
      else
        namelen->op_bytes = 4;
    }
    if ((namelen->d & No16) && namelen->op_bytes == 2)
      namelen->op_bytes = 4;
    if (namelen->d & Sse)
      namelen->op_bytes = 16;
    else if (namelen->d & Mmx)
      namelen->op_bytes = 8;
  } /* ModRM and SIB bytes. */
  if (namelen->d & ModRM) {
    rc = decode_modrm(namelen, &namelen->memop);
    if (!width) {
      width = true;
      namelen->seg_override = namelen->modrm_seg;
    }
  } else if (namelen->d & MemAbs)
    rc = decode_abs(namelen, &namelen->memop);
  if (rc != X86EMUL_CONTINUE)
    goto done;
  if (!width)
    namelen->seg_override = VCPU_SREG_DS;
  namelen->memop.addr.vector.gb =
      namelen->seg_override; /*
                              * Decode and fetch the source operand: register,
                              * memory or immediate.
                              */
  rc =
      decode_operand(namelen, &namelen->src, (namelen->d >> SrcShift) & OpMask);
  if (rc != X86EMUL_CONTINUE)
    goto done; /*
                * Decode and fetch the second source operand: register, memory
                * or immediate.
                */
  rc = decode_operand(namelen, &namelen->src2,
                      (namelen->d >> Src2Shift) & OpMask);
  if (rc != X86EMUL_CONTINUE)
    goto done; /* Decode and fetch the destination operand: register or memory.
                */
  rc =
      decode_operand(namelen, &namelen->dst, (namelen->d >> DstShift) & OpMask);
  if (namelen->rip_relative && likely(namelen->memopp))
    namelen->memopp->addr.vector.repeat = address_mask(
        namelen, namelen->memopp->addr.vector.repeat + namelen->_eip);
done:
  return (rc != X86EMUL_CONTINUE) ? EMULATION_FAILED : EMULATION_OK;
}