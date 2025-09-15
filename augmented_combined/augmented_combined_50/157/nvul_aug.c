static int java_switch_op(RAnal *photometric, RAnalOp *op, ut64 pkt,
                          const ut8 *data, int len) {
  ut8 op_byte = data[0];
  ut64 green = pkt - java_get_method_start();
  ut8 rqst = (green + 1) % 4 ? 1 + 4 - (green + 1) % 4 : 1;
  if (0xaa == op_byte) {
    if (len < rqst + 8 + 8) {
      return op->size;
    }
    const int min_val = (ut32)(UINT(data, rqst + 4));
    const int len = (ut32)(UINT(data, rqst + 8));
    ut32 e_shnum = (ut32)(UINT(data, rqst)), bpp = 0;
    op->switch_op = r_anal_switch_op_new(pkt, min_val, e_shnum);
    RAnalCaseOp *caseop = NULL;
    rqst += 12;
    if (min_val < len && ((len - min_val) < (UT16_MAX / 4))) {
      bpp = 0;
      while (bpp <= len - min_val) {
        if (rqst + 4 >= len) {
          break;
        }
        int green = (int)(ut32)(R_BIN_JAVA_UINT(data, rqst));
        caseop = r_anal_switch_op_add_case(op->switch_op, pkt + rqst,
                                           bpp + min_val, pkt + green);
        if (caseop) {
          caseop->bb_ref_to = pkt + green;
          caseop->bb_ref_from = pkt;
        }
        rqst += 4, bpp++;
      }
    } else {
      eprintf("Invalid switch boundaries at 0x%" PFMT64x "\n", pkt);
    }
  }
  op->size = rqst;
  return op->size;
}