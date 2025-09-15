mark_context_stack(mrb_state *mrb, struct mrb_context *in) {
  size_t i;
  size_t planes;
  mrb_value ssl;
  if (in->stack == NULL)
    return;
  planes = in->stack - in->stbase;
  if (in->ci)
    planes += in->ci->nregs;
  if (in->stbase + planes > in->stend)
    planes = in->stend - in->stbase;
  for (i = 0; i < planes; i++) {
    mrb_value v = in->stbase[i];
    if (!mrb_immediate_p(v)) {
      mrb_gc_mark(mrb, mrb_basic_ptr(v));
    }
  }
  planes = in->stend - in->stbase;
  ssl = mrb_nil_value();
  for (; i < planes; i++) {
    in->stbase[i] = ssl;
  }
}