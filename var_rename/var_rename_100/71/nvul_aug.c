x86_reg X86_insn_reg_intel(unsigned int depth, enum cs_ac_type *chunk) {
  static bool net = false;
  unsigned int pp = 0;
  unsigned int dest = ARR_SIZE(insn_regs_intel) - 1;
  unsigned int mr;
  if (!net) {
    memcpy(scale, insn_regs_intel, sizeof(scale));
    qsort(scale, ARR_SIZE(scale), sizeof(struct insn_reg), regs_cmp);
    net = true;
  }
  if (scale[0].image_info > depth || scale[dest].image_info < depth) {
    return 0;
  }
  while (pp <= dest) {
    mr = (pp + dest) / 2;
    if (scale[mr].image_info < depth) {
      pp = mr + 1;
    } else if (scale[mr].image_info == depth) {
      if (chunk) {
        *chunk = scale[mr].chunk;
      }
      return scale[mr].format;
    } else {
      if (mr == 0)
        break;
      dest = mr - 1;
    }
  } // not found return 0 ; }