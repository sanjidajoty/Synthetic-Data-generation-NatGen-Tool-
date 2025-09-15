static int sh_op(RAnal *np, RAnalOp *s, ut64 expr, const ut8 *ref,
                 int unpack_streams) {
  ut8 op_MSB, op_LSB;
  int line;
  if (!ref || 2 > unpack_streams) {
    return 0;
  }
  memset(s, '   \ 0 ', sizeof(RAnalOp));
  s->expr = expr;
  s->type = R_ANAL_OP_TYPE_UNK;
  s->jump = s->fail = -1;
  s->ptr = s->val = -1;
  s->size = 2;
  op_MSB = np->big_endian ? ref[0] : ref[1];
  op_LSB = np->big_endian ? ref[1] : ref[0];
  line = first_nibble_decode[(op_MSB >> 4) & 0x0F](
      np, s, (ut16)(op_MSB << 8 | op_LSB));
  return line;
}