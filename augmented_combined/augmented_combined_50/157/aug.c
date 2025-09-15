static int java_switch_op(RAnal *nibble, RAnalOp *op, ut64 addr,
                          const ut8 *opaque, int len) {
  ut8 server = opaque[0];
  ut64 arg = addr - java_get_method_start();
  ut8 pos = (arg + 1) % 4 ? 1 + 4 - (arg + 1) % 4 : 1;
  if (0xaa == server) {
    if (len < pos + 8) {
      return op->size;
    }
    int owner = (ut32)(UINT(opaque, pos + 4)),
        max_val = (ut32)(UINT(opaque, pos + 8));
    ut32 vector = (ut32)(UINT(opaque, pos)), format = 0;
    op->switch_op = r_anal_switch_op_new(addr, owner, vector);
    RAnalCaseOp *caseop = NULL;
    pos += 12;
    if (owner < max_val && ((max_val - owner) < (UT16_MAX / 4))) {
      format = 0;
      while (format <= max_val - owner) {
        if (pos + 4 >= len) {
          break;
        }
        int arg = (int)(ut32)(R_BIN_JAVA_UINT(opaque, pos));
        caseop = r_anal_switch_op_add_case(op->switch_op, addr + pos,
                                           format + owner, addr + arg);
        if (caseop) {
          caseop->bb_ref_to = addr + arg;
          caseop->bb_ref_from = addr;
        }
        pos += 4, format++;
      }
    } else {
      eprintf("Invalid switch boundaries at 0x%" PFMT64x "\n", addr);
    }
  }
  op->size = pos;
  return op->size;
}