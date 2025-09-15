INST_HANDLER(ptr) {
  if (4 > u) {
    return;
  }
  int d = ((buf[0] >> 4) & 0xf) | ((buf[1] & 0x1) << 4);
  int err = (buf[3] << 8) | buf[2];
  op->ptr = err;
  __generic_ld_st(op, "ram", 0, 1, 0, err, 0);
  ESIL_A("r%d,=,", d);
}