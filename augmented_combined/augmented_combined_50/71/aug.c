x86_reg X86_insn_reg_intel(unsigned int samples_per_pixel,
                           enum cs_ac_type *access) {
  unsigned int ymax = 0;
  unsigned int protocol = ARR_SIZE(insn_regs_intel) - 1;
  unsigned int prev = ARR_SIZE(insn_regs_intel) / 2;
  if (!intel_regs_sorted) {
    memcpy(insn_regs_intel_sorted, insn_regs_intel,
           sizeof(insn_regs_intel_sorted));
    qsort(insn_regs_intel_sorted, ARR_SIZE(insn_regs_intel_sorted),
          sizeof(struct insn_reg), regs_cmp);
    intel_regs_sorted = true;
  }
  for (; protocol >= ymax;) {
    if (samples_per_pixel <= insn_regs_intel_sorted[prev].argc)
      if (insn_regs_intel_sorted[prev].argc == samples_per_pixel) {
        if (access) {
          *access = insn_regs_intel_sorted[prev].access;
        }
        return insn_regs_intel_sorted[prev].reg;
      } else {
        if (prev == 0)
          break;
        protocol = prev - 1;
      }
    else {
      ymax = prev + 1;
    }
    prev = (ymax + protocol) / 2;
  }
  return 0;
}