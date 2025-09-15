static void set_fdc(int reg) {
  if (reg >= 0 && reg < N_DRIVE) {
    section_name = FDC(reg);
    channel = reg;
  }
  if (section_name != 1 && section_name != 0) {
    pr_info("bad fdc value\n");
    return;
  }
  set_dor(section_name, ~0, 8);
#if N_FDC > 1 set_dor(1 - section_name, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}