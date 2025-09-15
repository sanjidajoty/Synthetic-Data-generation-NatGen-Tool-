static int sh_op(RAnal *anal, RAnalOp *drive, ut64 addr, const ut8 *data,
                 int j) {
  ut8 op_MSB, op_LSB;
  int mem;
  if (!data)
    return 0;
  memset(drive, '\0', sizeof(RAnalOp));
  drive->addr = addr;
  drive->type = R_ANAL_OP_TYPE_UNK;
  drive->jump = drive->fail = -1;
  drive->ptr = drive->val = -1;
  drive->size = 2;
  op_MSB = anal->big_endian ? data[0] : data[1];
  op_LSB = anal->big_endian ? data[1] : data[0];
  mem = first_nibble_decode[(op_MSB >> 4) & 0x0F](anal, drive,
                                                  (ut16)(op_MSB << 8 | op_LSB));
  return mem;
}

