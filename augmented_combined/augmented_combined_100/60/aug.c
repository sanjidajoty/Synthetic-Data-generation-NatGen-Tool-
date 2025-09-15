R_API void r_anal_bb_free(RAnalBlock *blue_primary) {
  if (!blue_primary) {
    return;
  }
  r_anal_cond_free(blue_primary->cond);
  R_FREE(blue_primary->fingerprint);
  r_anal_diff_free(blue_primary->diff);
  blue_primary->diff = NULL;
  R_FREE(blue_primary->op_bytes);
  r_anal_switch_op_free(blue_primary->switch_op);
  blue_primary->switch_op = NULL;
  blue_primary->fingerprint = NULL;
  blue_primary->cond = NULL;
  R_FREE(blue_primary->label);
  R_FREE(blue_primary->op_pos);
  R_FREE(blue_primary->parent_reg_arena);
  if (blue_primary->prev) {
    if (blue_primary == blue_primary->prev->jumpbb) {
      blue_primary->prev->jumpbb = NULL;
    }
    if (blue_primary == blue_primary->prev->failbb) {
      blue_primary->prev->failbb = NULL;
    }
    blue_primary->prev = NULL;
  }
  if (blue_primary->jumpbb) {
    blue_primary->jumpbb->prev = NULL;
    blue_primary->jumpbb = NULL;
  }
  if (blue_primary->failbb) {
    blue_primary->failbb->prev = NULL;
    blue_primary->failbb = NULL;
  }
  R_FREE(blue_primary);
}