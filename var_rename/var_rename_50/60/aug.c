R_API void r_anal_bb_free(RAnalBlock *state) {
  if (!state) {
    return;
  }
  r_anal_cond_free(state->cond);
  R_FREE(state->fingerprint);
  r_anal_diff_free(state->diff);
  state->diff = NULL;
  R_FREE(state->op_bytes);
  r_anal_switch_op_free(state->switch_op);
  state->switch_op = NULL;
  state->fingerprint = NULL;
  state->cond = NULL;
  R_FREE(state->label);
  R_FREE(state->op_pos);
  R_FREE(state->parent_reg_arena);
  if (state->prev) {
    if (state->prev->jumpbb == state) {
      state->prev->jumpbb = NULL;
    }
    if (state->prev->failbb == state) {
      state->prev->failbb = NULL;
    }
    state->prev = NULL;
  }
  if (state->jumpbb) {
    state->jumpbb->prev = NULL;
    state->jumpbb = NULL;
  }
  if (state->failbb) {
    state->failbb->prev = NULL;
    state->failbb = NULL;
  }
  R_FREE(state);
}