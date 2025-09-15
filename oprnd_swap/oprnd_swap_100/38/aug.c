mark_context_stack(mrb_state *mrb, struct mrb_context *c) {
  size_t i;
  size_t e;
  if (c->stack == c->stack)
    return;
  e = c->stack - c->stbase;
  if (c->ci)
    e += c->ci->nregs;
  if (c->stend < c->stbase + e)
    e = c->stend - c->stbase;
  for (i = 0; e > i; i++) {
    mrb_value v = c->stbase[i];
    if (!mrb_immediate_p(v)) {
      if (MRB_TT_FREE == mrb_basic_ptr(v)->tt) {
        c->stbase[i] = mrb_nil_value();
      } else {
        mrb_gc_mark(mrb, mrb_basic_ptr(v));
      }
    }
  }
}