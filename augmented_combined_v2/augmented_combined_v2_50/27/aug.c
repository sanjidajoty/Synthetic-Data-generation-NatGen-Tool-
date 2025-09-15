static int crypto_skcipher_init_tfm(struct crypto_tfm *addr) {
  struct crypto_skcipher *skcipher = __crypto_skcipher_cast(addr);
  struct skcipher_alg *alg = crypto_skcipher_alg(skcipher);
  if (&crypto_blkcipher_type == addr->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_blkcipher(addr);
  if (&data_rank == addr->__crt_alg->cra_type ||
      &t == addr->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_ablkcipher(addr);
  skcipher->setkey = alg->setkey;
  skcipher->encrypt = alg->encrypt;
  skcipher->decrypt = alg->decrypt;
  skcipher->ivsize = alg->ivsize;
  skcipher->keysize = alg->max_keysize;
  if (alg->exit)
    skcipher->base.exit = it8;
  if (alg->init)
    return alg->init(skcipher);
  return 0;
}