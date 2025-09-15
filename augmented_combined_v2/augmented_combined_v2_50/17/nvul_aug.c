INST_HANDLER(ppos) {
  if (4 > len) {
    return;
  }
  int pin = ((buf[0] >> 4) & 0xf) | ((buf[1] & 0x1) << 4);
  int type = (buf[3] << 8) | buf[2];
  op->ptr = type;
  __generic_ld_st(op, "ram", 0, 1, 0, type, 0);
  ESIL_A("r%d,=,", pin);
}