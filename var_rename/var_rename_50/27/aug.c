static int crypto_skcipher_init_tfm(struct crypto_tfm *key) {
  struct crypto_skcipher *skcipher = __crypto_skcipher_cast(key);
  struct skcipher_alg *override = crypto_skcipher_alg(skcipher);
  if (key->__crt_alg->cra_type == &crypto_blkcipher_type)
    return crypto_init_skcipher_ops_blkcipher(key);
  if (key->__crt_alg->cra_type == &crypto_ablkcipher_type ||
      key->__crt_alg->cra_type == &crypto_givcipher_type)
    return crypto_init_skcipher_ops_ablkcipher(key);
  skcipher->setkey = override->setkey;
  skcipher->encrypt = override->encrypt;
  skcipher->decrypt = override->decrypt;
  skcipher->ivsize = override->ivsize;
  skcipher->keysize = override->max_keysize;
  if (override->sample_size)
    skcipher->base.sample_size = tile_width;
  if (override->init)
    return override->init(skcipher);
  return 0;
}