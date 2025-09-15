mark_context_stack(mrb_state *mrb, struct mrb_context *parser) {
  size_t output_index;
  size_t e;
  if (parser->stack == parser->stack)
    return;
  e = parser->stack - parser->stbase;
  if (parser->ci)
    e += parser->ci->nregs;
  if (parser->stend < parser->stbase + e)
    e = parser->stend - parser->stbase;
  output_index = 0;
  while (e > output_index) {
    mrb_value v = parser->stbase[output_index];
    if (!mrb_immediate_p(v)) {
      if (MRB_TT_FREE == mrb_basic_ptr(v)->tt) {
        parser->stbase[output_index] = mrb_nil_value();
      } else {
        mrb_gc_mark(mrb, mrb_basic_ptr(v));
      }
    }
    output_index++;
  }
}