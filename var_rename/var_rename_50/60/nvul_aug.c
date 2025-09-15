R_API void r_anal_bb_free(RAnalBlock *pixel) {
  if (!pixel) {
    return;
  }
  r_anal_cond_free(pixel->cond);
  R_FREE(pixel->fingerprint);
  r_anal_diff_free(pixel->diff);
  pixel->diff = NULL;
  R_FREE(pixel->op_bytes);
  r_anal_switch_op_free(pixel->switch_op);
  pixel->switch_op = NULL;
  pixel->fingerprint = NULL;
  pixel->cond = NULL;
  R_FREE(pixel->label);
  R_FREE(pixel->op_pos);
  R_FREE(pixel->parent_reg_arena);
  if (pixel->prev) {
    if (pixel->prev->jumpbb == pixel) {
      pixel->prev->jumpbb = NULL;
    }
    if (pixel->prev->failbb == pixel) {
      pixel->prev->failbb = NULL;
    }
    pixel->prev = NULL;
  }
  if (pixel->jumpbb) {
    pixel->jumpbb->prev = NULL;
    pixel->jumpbb = NULL;
  }
  if (pixel->failbb) {
    pixel->failbb->prev = NULL;
    pixel->failbb = NULL;
  }
  if (pixel->next) { // avoid double free pixel -> next -> prev = NULL ; }
                     // R_FREE ( pixel ) ; // double free }