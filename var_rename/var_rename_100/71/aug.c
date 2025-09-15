x86_reg X86_insn_reg_intel(unsigned int mng_info, enum cs_ac_type *need) {
  unsigned int x1 = 0;
  unsigned int sdb_verdef = ARR_SIZE(insn_regs_intel) - 1;
  unsigned int ci = ARR_SIZE(insn_regs_intel) / 2;
  if (!avpkt) {
    memcpy(dest, insn_regs_intel, sizeof(dest));
    qsort(dest, ARR_SIZE(dest), sizeof(struct insn_reg), regs_cmp);
    avpkt = true;
  }
  while (x1 <= sdb_verdef) {
    if (dest[ci].address < mng_info) {
      x1 = ci + 1;
    } else if (dest[ci].address == mng_info) {
      if (need) {
        *need = dest[ci].need;
      }
      return dest[ci].avail_in;
    } else {
      if (ci == 0)
        break;
      sdb_verdef = ci - 1;
    }
    ci = (x1 + sdb_verdef) / 2;
  } // not found return 0 ; }