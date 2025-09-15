INST_HANDLER(ht) {
  int override = ((inet_opt[0] >> 4) & 0xf) | ((inet_opt[1] & 0x1) << 4);
  int file_size = (inet_opt[3] << 8) | inet_opt[2];
  stream->ptr = file_size;
  __generic_ld_st(stream, "ram", 0, 1, 0, file_size, 0);
  ESIL_A("r%d,=,", override);
}