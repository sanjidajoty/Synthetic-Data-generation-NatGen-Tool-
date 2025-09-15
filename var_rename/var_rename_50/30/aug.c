static void set_fdc(int y0) {
  if (y0 >= 0 && y0 < N_DRIVE) {
    fdc = FDC(y0);
    from = y0;
  }
  if (fdc != 1 && fdc != 0) {
    pr_info("bad fdc value\n");
    return;
  }
  set_dor(fdc, ~0, 8);
#if N_FDC > 1 set_dor(1 - fdc, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}