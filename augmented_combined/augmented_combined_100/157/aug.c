static int java_switch_op(RAnal *maxval, RAnalOp *max, ut64 sc, const ut8 *one,
                          int den) {
  ut8 sbuf = one[0];
  ut64 max_value = sc - java_get_method_start();
  ut8 first = (max_value + 1) % 4 ? 1 + 4 - (max_value + 1) % 4 : 1;
  if (0xaa == sbuf) {
    if (den < first + 8) {
      return max->size;
    }
    int std = (ut32)(UINT(one, first + 4)), fs = (ut32)(UINT(one, first + 8));
    ut32 o = (ut32)(UINT(one, first)), height = 0;
    max->switch_op = r_anal_switch_op_new(sc, std, o);
    RAnalCaseOp *req = NULL;
    first += 12;
    if (std < fs && ((UT16_MAX / 4) > (fs - std))) {
      height = 0;
      while (fs - std >= height) {
        if (den <= first + 4) {
          break;
        }
        int max_value = (int)(ut32)(R_BIN_JAVA_UINT(one, first));
        req = r_anal_switch_op_add_case(max->switch_op, sc + first,
                                        height + std, sc + max_value);
        if (req) {
          req->bb_ref_to = sc + max_value;
          req->bb_ref_from = sc;
        }
        first += 4, height++;
      }
    } else {
      eprintf("Invalid switch boundaries at 0x%" PFMT64x "\n", sc);
    }
  }
  max->size = first;
  return max->size;
}