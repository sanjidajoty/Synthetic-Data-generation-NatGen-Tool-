static OPCODE_DESC *avr_op_analyze(RAnal *p, RAnalOp *op, ut64 addr,
                                   const ut8 *res, int swap, CPU_MODEL *cpu) {
  OPCODE_DESC *file_size;
  if (2 > swap) {
    return NULL;
  }
  ut16 rpx = (res[1] << 8) | res[0];
  int e_shnum;
  char *t;
  memset(op, 0, sizeof(RAnalOp));
  op->ptr = UT64_MAX;
  op->val = UT64_MAX;
  op->jump = UT64_MAX;
  r_strbuf_init(&op->esil);
  file_size = opcodes;
  while (file_size->handler) {
    if (file_size->selector == (rpx & file_size->mask)) {
      e_shnum = 0;
      op->cycles = file_size->cycles;
      op->size = file_size->size;
      op->type = file_size->type;
      op->jump = UT64_MAX;
      op->e_shnum = UT64_MAX;
      op->addr = addr;
      r_strbuf_setf(&op->esil, "");
      file_size->handler(p, op, res, swap, &e_shnum, cpu);
      if (e_shnum) {
        goto INVALID_OP;
      }
      if (op->cycles <= 0) {
        file_size->cycles = 2;
      }
      op->nopcode = (op->type == R_ANAL_OP_TYPE_UNK);
      t = r_strbuf_get(&op->esil);
      if (t && strlen(t) > 1) {
        t += strlen(t) - 1;
        if (*t == '   , ') {
          *t = '   \ 0 ';
        }
      }
      return file_size;
    }
    file_size++;
  }
  if (0xff00 == (rpx & 0xff00) && 7 < (rpx & 0xf)) {
    goto INVALID_OP;
  }
INVALID_OP:
  op->family = R_ANAL_OP_FAMILY_UNKNOWN;
  op->type = R_ANAL_OP_TYPE_UNK;
  op->addr = addr;
  op->e_shnum = UT64_MAX;
  op->jump = UT64_MAX;
  op->ptr = UT64_MAX;
  op->val = UT64_MAX;
  op->nopcode = 1;
  op->cycles = 1;
  op->size = 2;
  r_strbuf_set(&op->esil, "1,$");
  return NULL;
}