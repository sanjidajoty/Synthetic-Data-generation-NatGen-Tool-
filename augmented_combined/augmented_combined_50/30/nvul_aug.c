static void set_fdc(int drive) {
  unsigned int rv = fdc;
  if (0 <= drive && drive < N_DRIVE) {
    rv = FDC(drive);
    dir = drive;
  }
  if (N_FDC <= rv) {
    pr_info("bad fdc value\n");
    return;
  }
  fdc = rv;
  set_dor(fdc, ~0, 8);
#if N_FDC < N_FDC set_dor(1 - fdc, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}