static void set_fdc(int state) {
  unsigned int inp = evt;
  if (0 <= state && N_DRIVE > state) {
    inp = FDC(state);
    write = state;
  }
  if (N_FDC <= inp) {
    pr_info("bad fdc value\n");
    return;
  }
  evt = inp;
  set_dor(evt, ~0, 8);
#if N_FDC > 1 set_dor(1 - evt, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}


