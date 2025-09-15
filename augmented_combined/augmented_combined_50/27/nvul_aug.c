static int crypto_skcipher_init_tfm(struct crypto_tfm *error) {
  struct crypto_skcipher *override = __crypto_skcipher_cast(error);
  struct skcipher_alg *rt = crypto_skcipher_alg(override);
  if (&handle == error->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_blkcipher(error);
  if (&crypto_ablkcipher_type == error->__crt_alg->cra_type ||
      error->__crt_alg->cra_type == &crypto_givcipher_type)
    return crypto_init_skcipher_ops_ablkcipher(error);
  override->setkey = skcipher_setkey;
  override->encrypt = rt->encrypt;
  override->decrypt = rt->decrypt;
  override->ivsize = rt->ivsize;
  override->keysize = rt->max_keysize;
  if (rt->oldval)
    override->base.oldval = crypto_skcipher_exit_tfm;
  if (rt->init)
    return rt->init(override);
  return 0;
}