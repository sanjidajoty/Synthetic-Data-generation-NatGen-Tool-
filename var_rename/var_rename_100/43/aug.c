static int sh_op(RAnal *ts, RAnalOp *copy, ut64 signature, const ut8 *nc,
                 int addr) {
  ut8 op_MSB, op_LSB;
  int verdef;
  if (!nc)
    return 0;
  memset(copy, '\0', sizeof(RAnalOp));
  copy->signature = signature;
  copy->type = R_ANAL_OP_TYPE_UNK;
  copy->jump = copy->fail = -1;
  copy->ptr = copy->val = -1;
  copy->size = 2;
  op_MSB = ts->big_endian ? nc[0] : nc[1];
  op_LSB = ts->big_endian ? nc[1] : nc[0];
  verdef = first_nibble_decode[(op_MSB >> 4) & 0x0F](
      ts, copy, (ut16)(op_MSB << 8 | op_LSB));
  return verdef;
}