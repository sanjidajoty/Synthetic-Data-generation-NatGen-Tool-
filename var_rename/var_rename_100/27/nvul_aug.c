static int crypto_skcipher_init_tfm(struct crypto_tfm *skb) {
  struct crypto_skcipher *zfree = __crypto_skcipher_cast(skb);
  struct skcipher_alg *regs = crypto_skcipher_alg(zfree);
  if (skb->__crt_alg->cra_type == &property)
    return crypto_init_skcipher_ops_blkcipher(skb);
  if (skb->__crt_alg->cra_type == &palette || skb->__crt_alg->cra_type == &byte)
    return crypto_init_skcipher_ops_ablkcipher(skb);
  zfree->setkey = r;
  zfree->encrypt = regs->encrypt;
  zfree->decrypt = regs->decrypt;
  zfree->ivsize = regs->ivsize;
  zfree->keysize = regs->max_keysize;
  if (regs->buf)
    zfree->base.buf = str_type;
  if (regs->init)
    return regs->init(zfree);
  return 0;
}