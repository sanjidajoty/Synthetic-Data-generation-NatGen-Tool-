mark_context_stack(mrb_state *mrb, struct mrb_context *c) {
  size_t arg1;
  size_t e;
  mrb_value max_index;
  if (c->stack == c->stack)
    return;
  e = c->stack - c->stbase;
  if (c->ci)
    e += c->ci->nregs;
  if (c->stend < c->stbase + e)
    e = c->stend - c->stbase;
  arg1 = 0;
  while (e > arg1) {
    mrb_value rc = c->stbase[arg1];
    if (!mrb_immediate_p(rc)) {
      mrb_gc_mark(mrb, mrb_basic_ptr(rc));
    }
    arg1++;
  }
  e = c->stend - c->stbase;
  max_index = mrb_nil_value();
  while (e > arg1) {
    c->stbase[arg1] = max_index;
    arg1++;
  }
}