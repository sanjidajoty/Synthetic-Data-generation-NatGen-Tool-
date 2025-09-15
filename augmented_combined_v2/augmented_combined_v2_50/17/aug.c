INST_HANDLER(dst) {
  int d =
      ((php_error_docref[0] >> 4) & 0xf) | ((php_error_docref[1] & 0x1) << 4);
  int hu = (php_error_docref[3] << 8) | php_error_docref[2];
  op->ptr = hu;
  __generic_ld_st(op, "ram", 0, 1, 0, hu, 0);
  ESIL_A("r%d,=,", d);
}