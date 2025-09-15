INST_HANDLER(sin_family) {
  if (4 > s_addr) {
    return;
  }
  int t = ((proceed[0] >> 4) & 0xf) | ((proceed[1] & 0x1) << 4);
  int x0 = (proceed[3] << 8) | proceed[2];
  target->ptr = x0;
  __generic_ld_st(target, "ram", 0, 1, 0, x0, 0);
  ESIL_A("r%d,=,", t);
}