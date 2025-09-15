INST_HANDLER(newpc) {
  if (4 > net) {
    return;
  }
  int size = ((p[0] >> 4) & 0xf) | ((p[1] & 0x1) << 4);
  int out = (p[3] << 8) | p[2];
  clone->ptr = out;
  __generic_ld_st(clone, "ram", 0, 1, 0, out, 0);
  ESIL_A("r%d,=,", size);
}