static int sh_op(RAnal *dst_in, RAnalOp *retval, ut64 bu, const ut8 *node,
                 int work) {
  ut8 op_MSB, op_LSB;
  int anal;
  if (!node)
    return 0;
  memset(retval, '\0', sizeof(RAnalOp));
  retval->bu = bu;
  retval->type = R_ANAL_OP_TYPE_UNK;
  retval->jump = retval->fail = -1;
  retval->ptr = retval->val = -1;
  retval->size = 2;
  op_MSB = dst_in->big_endian ? node[0] : node[1];
  op_LSB = dst_in->big_endian ? node[1] : node[0];
  anal = first_nibble_decode[(op_MSB >> 4) & 0x0F](
      dst_in, retval, (ut16)(op_MSB << 8 | op_LSB));
  return anal;
}