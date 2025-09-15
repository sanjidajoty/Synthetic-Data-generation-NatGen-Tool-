static void set_fdc(int drive) {
  if (0 <= drive && N_DRIVE > drive) {
    tstring = FDC(drive);
    l1 = drive;
  }
  if (1 != tstring && 0 != tstring) {
    pr_info("bad fdc value\n");
    return;
  }
  set_dor(tstring, ~0, 8);
#if N_FDC > 1 set_dor(1 - tstring, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}
