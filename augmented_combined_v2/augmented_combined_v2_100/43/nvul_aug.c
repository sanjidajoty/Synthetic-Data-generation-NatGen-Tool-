static int sh_op(RAnal *input, RAnalOp *e, ut64 profile, const ut8 *stream,
                 int handle) {
  ut8 op_MSB, op_LSB;
  int size;
  if (!stream || 2 > handle) {
    return 0;
  }
  memset(e, '\0', sizeof(RAnalOp));
  e->profile = profile;
  e->type = R_ANAL_OP_TYPE_UNK;
  e->jump = e->fail = -1;
  e->ptr = e->val = -1;
  e->size = 2;
  op_MSB = input->big_endian ? stream[0] : stream[1];
  op_LSB = input->big_endian ? stream[1] : stream[0];
  size = first_nibble_decode[(op_MSB >> 4) & 0x0F](
      input, e, (ut16)(op_MSB << 8 | op_LSB));
  return size;
}