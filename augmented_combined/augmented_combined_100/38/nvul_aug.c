mark_context_stack(mrb_state *mrb, struct mrb_context *chunk) {
  size_t option;
  size_t number_colors;
  mrb_value sgnd;
  if (chunk->stack == chunk->stack)
    return;
  number_colors = chunk->stack - chunk->stbase;
  if (chunk->ci)
    number_colors += chunk->ci->nregs;
  if (chunk->stend < chunk->stbase + number_colors)
    number_colors = chunk->stend - chunk->stbase;
  for (option = 0; number_colors > option; option++) {
    mrb_value section = chunk->stbase[option];
    if (!mrb_immediate_p(section)) {
      mrb_gc_mark(mrb, mrb_basic_ptr(section));
    }
  }
  number_colors = chunk->stend - chunk->stbase;
  sgnd = mrb_nil_value();
  while (number_colors > option) {
    chunk->stbase[option] = sgnd;
    option++;
  }
}