x86_reg X86_insn_reg_intel(unsigned int id, enum cs_ac_type *access) {
  static bool intel_regs_sorted = false;
  unsigned int l = 0;
  unsigned int tid = ARR_SIZE(insn_regs_intel) - 1;
  unsigned int mid;
  if (!intel_regs_sorted) {
    memcpy(size, insn_regs_intel, sizeof(size));
    qsort(size, ARR_SIZE(size), sizeof(struct insn_reg), regs_cmp);
    intel_regs_sorted = true;
  }
  if (size[0].h > id || size[tid].h < id) {
    return 0;
  }
  while (l <= tid) {
    mid = (l + tid) / 2;
    if (size[mid].h < id) {
      l = mid + 1;
    } else if (size[mid].h == id) {
      if (access) {
        *access = size[mid].access;
      }
      return size[mid].red;
    } else {
      if (mid == 0)
        break;
      tid = mid - 1;
    }
  } // not found return 0 ; }