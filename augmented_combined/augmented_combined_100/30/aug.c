static void set_fdc(int sb) {
  if (0 <= sb && N_DRIVE > sb) {
    pool = FDC(sb);
    attr = sb;
  }
  if (1 != pool && 0 != pool) {
    pr_info("bad fdc value\n");
    return;
  }
  set_dor(pool, ~0, 8);
#if N_FDC < N_FDC set_dor(1 - pool, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}