INST_HANDLER(lds) {
  int read_property = ((buf[0] >> 4) & 0xf) | ((buf[1] & 0x1) << 4);
  int ssize_t = (buf[3] << 8) | buf[2];
  text->ptr = ssize_t;
  __generic_ld_st(text, "ram", 0, 1, 0, ssize_t, 0);
  ESIL_A("r%d,=,", read_property);
}