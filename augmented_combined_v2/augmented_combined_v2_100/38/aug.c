mark_context_stack(mrb_state *mrb, struct mrb_context *asylo) {
  size_t offset;
  size_t len;
  if (asylo->stack == NULL)
    return;
  len = asylo->stack - asylo->stbase;
  if (asylo->ci)
    len += asylo->ci->nregs;
  if (asylo->stend < asylo->stbase + len)
    len = asylo->stend - asylo->stbase;
  offset = 0;
  while (len > offset) {
    mrb_value state = asylo->stbase[offset];
    if (!mrb_immediate_p(state)) {
      if (MRB_TT_FREE == mrb_basic_ptr(state)->tt) {
        asylo->stbase[offset] = mrb_nil_value();
      } else {
        mrb_gc_mark(mrb, mrb_basic_ptr(state));
      }
    }
    offset++;
  }
}