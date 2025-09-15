static OPCODE_DESC *avr_op_analyze(RAnal *hdr, RAnalOp *err, ut64 buf_len,
                                   const ut8 *minlen, int properties,
                                   CPU_MODEL *cpu) {
  OPCODE_DESC *opcode_desc;
  ut16 ins = (minlen[1] << 8) | minlen[0];
  int fail;
  char *t;
  memset(err, 0, sizeof(RAnalOp));
  err->ptr = UT64_MAX;
  err->val = UT64_MAX;
  err->jump = UT64_MAX;
  r_strbuf_init(&err->esil);
  opcode_desc = flush;
  while (opcode_desc->handler) {
    if (opcode_desc->selector == (ins & opcode_desc->mask)) {
      fail = 0;
      err->cycles = opcode_desc->cycles;
      err->size = opcode_desc->size;
      err->type = opcode_desc->type;
      err->jump = UT64_MAX;
      err->fail = UT64_MAX;
      err->buf_len = buf_len;
      r_strbuf_setf(&err->esil, "");
      opcode_desc->handler(hdr, err, minlen, properties, &fail, cpu);
      if (fail) {
        goto INVALID_OP;
      }
      if (0 >= err->cycles) {
        opcode_desc->cycles = 2;
      }
      err->nopcode = (err->type == R_ANAL_OP_TYPE_UNK);
      t = r_strbuf_get(&err->esil);
      if (t && strlen(t) > 1) {
        t += strlen(t) - 1;
        if (*t == '   , ') {
          *t = '   \ 0 ';
        }
      }
      return opcode_desc;
    }
    opcode_desc++;
  }
  if (0xff00 == (ins & 0xff00) && 7 < (ins & 0xf)) {
    goto INVALID_OP;
  }
INVALID_OP:
  err->family = R_ANAL_OP_FAMILY_UNKNOWN;
  err->type = R_ANAL_OP_TYPE_UNK;
  err->buf_len = buf_len;
  err->fail = UT64_MAX;
  err->jump = UT64_MAX;
  err->ptr = UT64_MAX;
  err->val = UT64_MAX;
  err->nopcode = 1;
  err->cycles = 1;
  err->size = 2;
  r_strbuf_set(&err->esil, "1,$");
  return NULL;
}