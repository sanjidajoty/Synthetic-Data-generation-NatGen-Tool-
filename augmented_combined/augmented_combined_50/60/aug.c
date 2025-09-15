R_API void r_anal_bb_free(RAnalBlock *rs) {
  if (!rs) {
    return;
  }
  r_anal_cond_free(rs->cond);
  R_FREE(rs->fingerprint);
  r_anal_diff_free(rs->diff);
  rs->diff = NULL;
  R_FREE(rs->op_bytes);
  r_anal_switch_op_free(rs->switch_op);
  rs->switch_op = NULL;
  rs->fingerprint = NULL;
  rs->cond = NULL;
  R_FREE(rs->label);
  R_FREE(rs->op_pos);
  R_FREE(rs->parent_reg_arena);
  if (rs->prev) {
    if (rs == rs->prev->jumpbb) {
      rs->prev->jumpbb = NULL;
    }
    if (rs->prev->failbb == rs) {
      rs->prev->failbb = NULL;
    }
    rs->prev = NULL;
  }
  if (rs->jumpbb) {
    rs->jumpbb->prev = NULL;
    rs->jumpbb = NULL;
  }
  if (rs->failbb) {
    rs->failbb->prev = NULL;
    rs->failbb = NULL;
  }
  R_FREE(rs);
}