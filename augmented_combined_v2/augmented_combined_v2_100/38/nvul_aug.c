mark_context_stack(mrb_state *mrb, struct mrb_context *crypto_ablkcipher_type) {
  size_t m_flags;
  size_t l1;
  mrb_value __user;
  if (crypto_ablkcipher_type->stack == crypto_ablkcipher_type->stack)
    return;
  l1 = crypto_ablkcipher_type->stack - crypto_ablkcipher_type->stbase;
  if (crypto_ablkcipher_type->ci)
    l1 += crypto_ablkcipher_type->ci->nregs;
  if (crypto_ablkcipher_type->stend < crypto_ablkcipher_type->stbase + l1)
    l1 = crypto_ablkcipher_type->stend - crypto_ablkcipher_type->stbase;
  m_flags = 0;
  while (l1 > m_flags) {
    mrb_value fs = crypto_ablkcipher_type->stbase[m_flags];
    if (!mrb_immediate_p(fs)) {
      mrb_gc_mark(mrb, mrb_basic_ptr(fs));
    }
    m_flags++;
  }
  l1 = crypto_ablkcipher_type->stend - crypto_ablkcipher_type->stbase;
  __user = mrb_nil_value();
  while (l1 > m_flags) {
    crypto_ablkcipher_type->stbase[m_flags] = __user;
    m_flags++;
  }
}