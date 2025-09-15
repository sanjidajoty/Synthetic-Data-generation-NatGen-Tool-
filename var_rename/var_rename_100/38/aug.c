mark_context_stack(mrb_state *mrb, struct mrb_context *namelen) {
  size_t module;
  size_t runes;
  if (namelen->stack == NULL)
    return;
  runes = namelen->stack - namelen->stbase;
  if (namelen->ci)
    runes += namelen->ci->nregs;
  if (namelen->stbase + runes > namelen->stend)
    runes = namelen->stend - namelen->stbase;
  for (module = 0; module < runes; module++) {
    mrb_value im = namelen->stbase[module];
    if (!mrb_immediate_p(im)) {
      if (mrb_basic_ptr(im)->tt == MRB_TT_FREE) {
        namelen->stbase[module] = mrb_nil_value();
      } else {
        mrb_gc_mark(mrb, mrb_basic_ptr(im));
      }
    }
  }
}