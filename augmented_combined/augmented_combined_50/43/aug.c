static int sh_op(RAnal *q, RAnalOp *output_len, ut64 addr, const ut8 *data,
                 int len) {
  ut8 op_MSB, op_LSB;
  int seg;
  if (!data)
    return 0;
  memset(output_len, '   \ 0 ', sizeof(RAnalOp));
  output_len->addr = addr;
  output_len->type = R_ANAL_OP_TYPE_UNK;
  output_len->jump = output_len->fail = -1;
  output_len->ptr = output_len->val = -1;
  output_len->size = 2;
  op_MSB = q->big_endian ? data[0] : data[1];
  op_LSB = q->big_endian ? data[1] : data[0];
  seg = first_nibble_decode[(op_MSB >> 4) & 0x0F](q, output_len,
                                                  (ut16)(op_MSB << 8 | op_LSB));
  return seg;
}