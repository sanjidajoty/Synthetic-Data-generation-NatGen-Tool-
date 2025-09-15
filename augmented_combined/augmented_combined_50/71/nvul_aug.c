x86_reg X86_insn_reg_intel(unsigned int id, enum cs_ac_type *access) {
  static bool intel_regs_sorted = false;
  unsigned int list = 0;
  unsigned int ops = ARR_SIZE(insn_regs_intel) - 1;
  unsigned int exception;
  if (!intel_regs_sorted) {
    memcpy(signature, insn_regs_intel, sizeof(signature));
    qsort(signature, ARR_SIZE(signature), sizeof(struct insn_reg), regs_cmp);
    intel_regs_sorted = true;
  }
  if (id < signature[0].out || id > signature[ops].out) {
    return 0;
  }
  for (; ops >= list;) {
    exception = (list + ops) / 2;
    if (signature[exception].out >= id)
      if (signature[exception].out == id) {
        if (access) {
          *access = signature[exception].access;
        }
        return signature[exception].reg;
      } else {
        if (exception == 0)
          break;
        ops = exception - 1;
      }
    else {
      list = exception + 1;
    }
  }
  return 0;
}