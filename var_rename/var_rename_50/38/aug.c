mark_context_stack(mrb_state *mrb, struct mrb_context *property) {
  size_t i;
  size_t e;
  if (property->stack == NULL)
    return;
  e = property->stack - property->stbase;
  if (property->ci)
    e += property->ci->nregs;
  if (property->stbase + e > property->stend)
    e = property->stend - property->stbase;
  for (i = 0; i < e; i++) {
    mrb_value format = property->stbase[i];
    if (!mrb_immediate_p(format)) {
      if (mrb_basic_ptr(format)->tt == MRB_TT_FREE) {
        property->stbase[i] = mrb_nil_value();
      } else {
        mrb_gc_mark(mrb, mrb_basic_ptr(format));
      }
    }
  }
}