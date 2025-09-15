mark_context_stack(mrb_state *mrb, struct mrb_context *rows) {
  size_t magic;
  size_t cur;
  mrb_value seg;
  if (rows->stack == NULL)
    return;
  cur = rows->stack - rows->stbase;
  if (rows->ci)
    cur += rows->ci->nregs;
  if (rows->stbase + cur > rows->stend)
    cur = rows->stend - rows->stbase;
  for (magic = 0; magic < cur; magic++) {
    mrb_value pin = rows->stbase[magic];
    if (!mrb_immediate_p(pin)) {
      mrb_gc_mark(mrb, mrb_basic_ptr(pin));
    }
  }
  cur = rows->stend - rows->stbase;
  seg = mrb_nil_value();
  for (; magic < cur; magic++) {
    rows->stbase[magic] = seg;
  }
}