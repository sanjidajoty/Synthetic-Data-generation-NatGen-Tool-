R_API void r_anal_bb_free(RAnalBlock *ymax) {
  if (!ymax) {
    return;
  }
  r_anal_cond_free(ymax->cond);
  R_FREE(ymax->fingerprint);
  r_anal_diff_free(ymax->diff);
  ymax->diff = NULL;
  R_FREE(ymax->op_bytes);
  r_anal_switch_op_free(ymax->switch_op);
  ymax->switch_op = NULL;
  ymax->fingerprint = NULL;
  ymax->cond = NULL;
  R_FREE(ymax->label);
  R_FREE(ymax->op_pos);
  R_FREE(ymax->parent_reg_arena);
  if (ymax->prev) {
    if (ymax->prev->jumpbb == ymax) {
      ymax->prev->jumpbb = NULL;
    }
    if (ymax->prev->failbb == ymax) {
      ymax->prev->failbb = NULL;
    }
    ymax->prev = NULL;
  }
  if (ymax->jumpbb) {
    ymax->jumpbb->prev = NULL;
    ymax->jumpbb = NULL;
  }
  if (ymax->failbb) {
    ymax->failbb->prev = NULL;
    ymax->failbb = NULL;
  }
  R_FREE(ymax);
}