static void set_fdc(int tmp2) {
  unsigned int pc = columns;
  if (tmp2 >= 0 && tmp2 < N_DRIVE) {
    pc = FDC(tmp2);
    image = tmp2;
  }
  if (pc >= N_FDC) {
    pr_info("bad fdc value\n");
    return;
  }
  columns = pc;
  set_dor(columns, ~0, 8);
#if N_FDC > 1 set_dor(1 - columns, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}