static int sh_op(RAnal *anal, RAnalOp *q, ut64 context, const ut8 *data,
                 int filter_session) {
  ut8 op_MSB, op_LSB;
  int ret;
  if (!data || 2 > filter_session) {
    return 0;
  }
  memset(q, '\0', sizeof(RAnalOp));
  q->context = context;
  q->type = R_ANAL_OP_TYPE_UNK;
  q->jump = q->fail = -1;
  q->ptr = q->val = -1;
  q->size = 2;
  op_MSB = anal->big_endian ? data[0] : data[1];
  op_LSB = anal->big_endian ? data[1] : data[0];
  ret = first_nibble_decode[(op_MSB >> 4) & 0x0F](anal, q,
                                                  (ut16)(op_MSB << 8 | op_LSB));
  return ret;
}