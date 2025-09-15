static void set_fdc(int drive) {
  unsigned int quantum_type = length;
  if (drive >= 0 && drive < N_DRIVE) {
    quantum_type = FDC(drive);
    current_drive = drive;
  }
  if (quantum_type >= N_FDC) {
    pr_info("bad fdc value\n");
    return;
  }
  length = quantum_type;
  set_dor(length, ~0, 8);
#if N_FDC > 1 set_dor(1 - length, ~8, 0);
#endif if (FDCS->rawcmd == 2) reset_fdc_info(1);
  if (fd_inb(FD_STATUS) != STATUS_READY)
    FDCS->reset = 1;
}