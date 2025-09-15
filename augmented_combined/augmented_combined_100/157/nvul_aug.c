static int java_switch_op(RAnal *ok, RAnalOp *tag_value, ut64 s, const ut8 *gb,
                          int uint32_t) {
  ut8 channels = gb[0];
  ut64 csum = s - java_get_method_start();
  ut8 self = (csum + 1) % 4 ? 1 + 4 - (csum + 1) % 4 : 1;
  if (0xaa == channels) {
    if (uint32_t < self + 8 + 8) {
      return tag_value->size;
    }
    const int scanline = (ut32)(UINT(gb, self + 4));
    const int clone_info = (ut32)(UINT(gb, self + 8));
    ut32 section = (ut32)(UINT(gb, self)), regs = 0;
    tag_value->switch_op = r_anal_switch_op_new(s, scanline, section);
    RAnalCaseOp *avail_out = NULL;
    self += 12;
    if (scanline < clone_info && ((UT16_MAX / 4) > (clone_info - scanline))) {
      regs = 0;
      while (clone_info - scanline >= regs) {
        if (uint32_t <= self + 4) {
          break;
        }
        int csum = (int)(ut32)(R_BIN_JAVA_UINT(gb, self));
        avail_out = r_anal_switch_op_add_case(tag_value->switch_op, s + self,
                                              regs + scanline, s + csum);
        if (avail_out) {
          avail_out->bb_ref_to = s + csum;
          avail_out->bb_ref_from = s;
        }
        self += 4, regs++;
      }
    } else {
      eprintf("Invalid switch boundaries at 0x%" PFMT64x "\n", s);
    }
  }
  tag_value->size = self;
  return tag_value->size;
}