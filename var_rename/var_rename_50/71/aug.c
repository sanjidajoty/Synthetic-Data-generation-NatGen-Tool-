x86_reg X86_insn_reg_intel(unsigned int oldval, enum cs_ac_type *access) {
  unsigned int code = 0;
  unsigned int reg = ARR_SIZE(insn_regs_intel) - 1;
  unsigned int ssize_t = ARR_SIZE(insn_regs_intel) / 2;
  if (!width) {
    memcpy(insn_regs_intel_sorted, insn_regs_intel,
           sizeof(insn_regs_intel_sorted));
    qsort(insn_regs_intel_sorted, ARR_SIZE(insn_regs_intel_sorted),
          sizeof(struct insn_reg), regs_cmp);
    width = true;
  }
  while (code <= reg) {
    if (insn_regs_intel_sorted[ssize_t].insn < oldval) {
      code = ssize_t + 1;
    } else if (insn_regs_intel_sorted[ssize_t].insn == oldval) {
      if (access) {
        *access = insn_regs_intel_sorted[ssize_t].access;
      }
      return insn_regs_intel_sorted[ssize_t].reg;
    } else {
      if (ssize_t == 0)
        break;
      reg = ssize_t - 1;
    }
    ssize_t = (code + reg) / 2;
  } // not found return 0 ; }