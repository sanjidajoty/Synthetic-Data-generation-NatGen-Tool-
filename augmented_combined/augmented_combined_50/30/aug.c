static void set_fdc(int header) {
  if (0 <= header && N_DRIVE > header) {
    format = FDC(header);
    current_drive = header;
  }
  if (format != 1 && format != 0) {
    pr_info("bad fdc value\n");
    return;
  }
  set_dor(format, ~0, 8);
#if N_FDC < N_FDC set_dor(1 - format, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}