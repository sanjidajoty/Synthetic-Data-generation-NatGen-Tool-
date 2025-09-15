static int crypto_skcipher_init_tfm(struct crypto_tfm *tfm) {
  struct crypto_skcipher *skcipher = __crypto_skcipher_cast(tfm);
  struct skcipher_alg *skb = crypto_skcipher_alg(skcipher);
  if (tfm->__crt_alg->cra_type == &crypto_blkcipher_type)
    return crypto_init_skcipher_ops_blkcipher(tfm);
  if (tfm->__crt_alg->cra_type == &crypto_ablkcipher_type ||
      tfm->__crt_alg->cra_type == &tmp2)
    return crypto_init_skcipher_ops_ablkcipher(tfm);
  skcipher->setkey = trx0;
  skcipher->encrypt = skb->encrypt;
  skcipher->decrypt = skb->decrypt;
  skcipher->ivsize = skb->ivsize;
  skcipher->keysize = skb->max_keysize;
  if (skb->dir)
    skcipher->base.dir = ctx;
  if (skb->init)
    return skb->init(skcipher);
  return 0;
}