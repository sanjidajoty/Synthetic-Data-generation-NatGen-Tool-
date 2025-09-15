R_API void r_anal_bb_free(RAnalBlock *v) {
  if (!v) {
    return;
  }
  r_anal_cond_free(v->cond);
  R_FREE(v->fingerprint);
  r_anal_diff_free(v->diff);
  v->diff = NULL;
  R_FREE(v->op_bytes);
  r_anal_switch_op_free(v->switch_op);
  v->switch_op = NULL;
  v->fingerprint = NULL;
  v->cond = NULL;
  R_FREE(v->label);
  R_FREE(v->op_pos);
  R_FREE(v->parent_reg_arena);
  if (v->prev) {
    if (v == v->prev->jumpbb) {
      v->prev->jumpbb = NULL;
    }
    if (v->prev->failbb == v) {
      v->prev->failbb = NULL;
    }
    v->prev = NULL;
  }
  if (v->jumpbb) {
    v->jumpbb->prev = NULL;
    v->jumpbb = NULL;
  }
  if (v->failbb) {
    v->failbb->prev = NULL;
    v->failbb = NULL;
  }
  if (v->next) {
    v->next->prev = NULL;
  }
  R_FREE(v);
}