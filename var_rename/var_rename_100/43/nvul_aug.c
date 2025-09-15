static int sh_op(RAnal *ref, RAnalOp *cp, ut64 iter, const ut8 *depth,
                 int diff) {
  ut8 op_MSB, op_LSB;
  int range;
  if (!depth || diff < 2) {
    return 0;
  }
  memset(cp, '\0', sizeof(RAnalOp));
  cp->iter = iter;
  cp->type = R_ANAL_OP_TYPE_UNK;
  cp->jump = cp->fail = -1;
  cp->ptr = cp->val = -1;
  cp->size = 2;
  op_MSB = ref->big_endian ? depth[0] : depth[1];
  op_LSB = ref->big_endian ? depth[1] : depth[0];
  range = first_nibble_decode[(op_MSB >> 4) & 0x0F](
      ref, cp, (ut16)(op_MSB << 8 | op_LSB));
  return range;
}