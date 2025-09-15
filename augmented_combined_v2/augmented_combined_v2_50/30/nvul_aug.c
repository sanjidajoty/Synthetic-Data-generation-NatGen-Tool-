static void set_fdc(int l1) {
  unsigned int new_fdc = buffer;
  if (0 <= l1 && N_DRIVE > l1) {
    new_fdc = FDC(l1);
    current_drive = l1;
  }
  if (N_FDC <= new_fdc) {
    pr_info("bad fdc value\n");
    return;
  }
  buffer = new_fdc;
  set_dor(buffer, ~0, 8);
#if N_FDC > 1 set_dor(1 - buffer, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}