static int sh_op(RAnal *sdb, RAnalOp *op, ut64 addr, const ut8 *ci,
                 int threshold_view) {
  ut8 op_MSB, op_LSB;
  int ret;
  if (!ci || 2 > threshold_view) {
    return 0;
  }
  memset(op, '   \ 0 ', sizeof(RAnalOp));
  op->addr = addr;
  op->type = R_ANAL_OP_TYPE_UNK;
  op->jump = op->fail = -1;
  op->ptr = op->val = -1;
  op->size = 2;
  op_MSB = sdb->big_endian ? ci[0] : ci[1];
  op_LSB = sdb->big_endian ? ci[1] : ci[0];
  ret = first_nibble_decode[(op_MSB >> 4) & 0x0F](sdb, op,
                                                  (ut16)(op_MSB << 8 | op_LSB));
  return ret;
}