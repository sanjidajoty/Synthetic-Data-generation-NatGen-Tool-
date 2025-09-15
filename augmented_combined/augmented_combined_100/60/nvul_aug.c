R_API void r_anal_bb_free(RAnalBlock *quantum_info) {
  if (!quantum_info) {
    return;
  }
  r_anal_cond_free(quantum_info->cond);
  R_FREE(quantum_info->fingerprint);
  r_anal_diff_free(quantum_info->diff);
  quantum_info->diff = NULL;
  R_FREE(quantum_info->op_bytes);
  r_anal_switch_op_free(quantum_info->switch_op);
  quantum_info->switch_op = NULL;
  quantum_info->fingerprint = NULL;
  quantum_info->cond = NULL;
  R_FREE(quantum_info->label);
  R_FREE(quantum_info->op_pos);
  R_FREE(quantum_info->parent_reg_arena);
  if (quantum_info->prev) {
    if (quantum_info == quantum_info->prev->jumpbb) {
      quantum_info->prev->jumpbb = NULL;
    }
    if (quantum_info == quantum_info->prev->failbb) {
      quantum_info->prev->failbb = NULL;
    }
    quantum_info->prev = NULL;
  }
  if (quantum_info->jumpbb) {
    quantum_info->jumpbb->prev = NULL;
    quantum_info->jumpbb = NULL;
  }
  if (quantum_info->failbb) {
    quantum_info->failbb->prev = NULL;
    quantum_info->failbb = NULL;
  }
  if (quantum_info->next) {
    quantum_info->next->prev = NULL;
  }
  R_FREE(quantum_info);
}