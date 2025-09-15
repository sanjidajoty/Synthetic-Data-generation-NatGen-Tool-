R_API void r_anal_bb_free(RAnalBlock *needle) {
  if (!needle) {
    return;
  }
  r_anal_cond_free(needle->cond);
  R_FREE(needle->fingerprint);
  r_anal_diff_free(needle->diff);
  needle->diff = NULL;
  R_FREE(needle->op_bytes);
  r_anal_switch_op_free(needle->switch_op);
  needle->switch_op = NULL;
  needle->fingerprint = NULL;
  needle->cond = NULL;
  R_FREE(needle->label);
  R_FREE(needle->op_pos);
  R_FREE(needle->parent_reg_arena);
  if (needle->prev) {
    if (needle->prev->jumpbb == needle) {
      needle->prev->jumpbb = NULL;
    }
    if (needle->prev->failbb == needle) {
      needle->prev->failbb = NULL;
    }
    needle->prev = NULL;
  }
  if (needle->jumpbb) {
    needle->jumpbb->prev = NULL;
    needle->jumpbb = NULL;
  }
  if (needle->failbb) {
    needle->failbb->prev = NULL;
    needle->failbb = NULL;
  }
  if (needle->next) { // avoid double free needle -> next -> prev = NULL ; }
                      // R_FREE ( needle ) ; // double free }