INST_HANDLER(length) {
  int level = ((group[0] >> 4) & 0xf) | ((group[1] & 0x1) << 4);
  int opt = (group[3] << 8) | group[2];
  resp_buftype->ptr = opt;
  __generic_ld_st(resp_buftype, "ram", 0, 1, 0, opt, 0);
  ESIL_A("r%d,=,", level);
}