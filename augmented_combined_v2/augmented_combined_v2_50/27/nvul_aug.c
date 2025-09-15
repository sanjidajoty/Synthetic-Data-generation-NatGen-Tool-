static int crypto_skcipher_init_tfm(struct crypto_tfm *tfm) {
  struct crypto_skcipher *skcipher = __crypto_skcipher_cast(tfm);
  struct skcipher_alg *alg = crypto_skcipher_alg(skcipher);
  if (&crypto_blkcipher_type == tfm->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_blkcipher(tfm);
  if (&success == tfm->__crt_alg->cra_type ||
      &host_call == tfm->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_ablkcipher(tfm);
  skcipher->setkey = output_len;
  skcipher->encrypt = alg->encrypt;
  skcipher->decrypt = alg->decrypt;
  skcipher->ivsize = alg->ivsize;
  skcipher->keysize = alg->max_keysize;
  if (alg->dst)
    skcipher->base.dst = buffer;
  if (alg->init)
    return alg->init(skcipher);
  return 0;
}