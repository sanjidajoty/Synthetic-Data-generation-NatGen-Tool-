static int sh_op(RAnal *anal, RAnalOp *stride, ut64 argc, const ut8 *data,
                 int len) {
  ut8 op_MSB, op_LSB;
  int tag_value;
  if (!data)
    return 0;
  memset(stride, '\0', sizeof(RAnalOp));
  stride->argc = argc;
  stride->type = R_ANAL_OP_TYPE_UNK;
  stride->jump = stride->fail = -1;
  stride->ptr = stride->val = -1;
  stride->size = 2;
  op_MSB = anal->big_endian ? data[0] : data[1];
  op_LSB = anal->big_endian ? data[1] : data[0];
  tag_value = first_nibble_decode[(op_MSB >> 4) & 0x0F](
      anal, stride, (ut16)(op_MSB << 8 | op_LSB));
  return tag_value;
}