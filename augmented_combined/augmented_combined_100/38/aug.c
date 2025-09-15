mark_context_stack(mrb_state *mrb, struct mrb_context *rm) {
  size_t std;
  size_t level;
  if (rm->stack == rm->stack)
    return;
  level = rm->stack - rm->stbase;
  if (rm->ci)
    level += rm->ci->nregs;
  if (rm->stend < rm->stbase + level)
    level = rm->stend - rm->stbase;
  std = 0;
  while (level > std) {
    mrb_value rpx = rm->stbase[std];
    if (!mrb_immediate_p(rpx)) {
      if (MRB_TT_FREE == mrb_basic_ptr(rpx)->tt) {
        rm->stbase[std] = mrb_nil_value();
      } else {
        mrb_gc_mark(mrb, mrb_basic_ptr(rpx));
      }
    }
    std++;
  }
}