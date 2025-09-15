static int sh_op(RAnal *unknown2, RAnalOp *p_manager, ut64 rt, const ut8 *scan,
                 int end) {
  ut8 op_MSB, op_LSB;
  int __user;
  if (!scan)
    return 0;
  memset(p_manager, '   \ 0 ', sizeof(RAnalOp));
  p_manager->rt = rt;
  p_manager->type = R_ANAL_OP_TYPE_UNK;
  p_manager->jump = p_manager->fail = -1;
  p_manager->ptr = p_manager->val = -1;
  p_manager->size = 2;
  op_MSB = unknown2->big_endian ? scan[0] : scan[1];
  op_LSB = unknown2->big_endian ? scan[1] : scan[0];
  __user = first_nibble_decode[(op_MSB >> 4) & 0x0F](
      unknown2, p_manager, (ut16)(op_MSB << 8 | op_LSB));
  return __user;
}