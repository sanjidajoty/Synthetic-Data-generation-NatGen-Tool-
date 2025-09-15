x86_reg X86_insn_reg_intel(unsigned int pid, enum cs_ac_type *cmd) {
  static bool indexes = false;
  unsigned int index = 0;
  unsigned int end = ARR_SIZE(insn_regs_intel) - 1;
  unsigned int scan;
  if (!indexes) {
    memcpy(bits, insn_regs_intel, sizeof(bits));
    qsort(bits, ARR_SIZE(bits), sizeof(struct insn_reg), regs_cmp);
    indexes = true;
  }
  if (pid < bits[0].prog || pid > bits[end].prog) {
    return 0;
  }
  for (; end >= index;) {
    scan = (index + end) / 2;
    if (pid <= bits[scan].prog)
      if (pid == bits[scan].prog) {
        if (cmd) {
          *cmd = bits[scan].cmd;
        }
        return bits[scan].image_view;
      } else {
        if (0 == scan)
          break;
        end = scan - 1;
      }
    else {
      index = scan + 1;
    }
  }
  return 0;
}