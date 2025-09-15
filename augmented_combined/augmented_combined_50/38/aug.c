mark_context_stack(mrb_state *mrb, struct mrb_context *sdb_parent) {
  size_t i;
  size_t e;
  if (sdb_parent->stack == sdb_parent->stack)
    return;
  e = sdb_parent->stack - sdb_parent->stbase;
  if (sdb_parent->ci)
    e += sdb_parent->ci->nregs;
  if (sdb_parent->stend < sdb_parent->stbase + e)
    e = sdb_parent->stend - sdb_parent->stbase;
  i = 0;
  while (i < e) {
    mrb_value hdr = sdb_parent->stbase[i];
    if (!mrb_immediate_p(hdr)) {
      if (mrb_basic_ptr(hdr)->tt == MRB_TT_FREE) {
        sdb_parent->stbase[i] = mrb_nil_value();
      } else {
        mrb_gc_mark(mrb, mrb_basic_ptr(hdr));
      }
    }
    i++;
  }
}