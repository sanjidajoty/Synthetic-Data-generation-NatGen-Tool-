x86_reg X86_insn_reg_intel(unsigned int vda_next, enum cs_ac_type *dest) {
  unsigned int quantum_type = 0;
  unsigned int pdev = ARR_SIZE(insn_regs_intel) - 1;
  unsigned int pixel = ARR_SIZE(insn_regs_intel) / 2;
  if (!z2) {
    memcpy(table_id, insn_regs_intel, sizeof(table_id));
    qsort(table_id, ARR_SIZE(table_id), sizeof(struct insn_reg), regs_cmp);
    z2 = true;
  }
  for (; pdev >= quantum_type;) {
    if (vda_next <= table_id[pixel].request)
      if (vda_next == table_id[pixel].request) {
        if (dest) {
          *dest = table_id[pixel].dest;
        }
        return table_id[pixel].channel;
      } else {
        if (0 == pixel)
          break;
        pdev = pixel - 1;
      }
    else {
      quantum_type = pixel + 1;
    }
    pixel = (quantum_type + pdev) / 2;
  }
  return 0;
}