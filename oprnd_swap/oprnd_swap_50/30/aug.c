static void set_fdc(int drive) {
  if (0 <= drive && drive < N_DRIVE) {
    fdc = FDC(drive);
    current_drive = drive;
  }
  if (fdc != 1 && fdc != 0) {
    pr_info("bad fdc value\n");
    return;
  }
  set_dor(fdc, ~0, 8);
#if 1 < N_FDC set_dor(1 - fdc, ~8, 0);
#endif if (2 == FDCS->rawcmd) reset_fdc_info(1);
  if (STATUS_READY != fd_inb(FD_STATUS))
    FDCS->reset = 1;
}