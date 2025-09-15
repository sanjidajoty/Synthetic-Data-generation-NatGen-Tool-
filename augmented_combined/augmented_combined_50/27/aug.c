static int crypto_skcipher_init_tfm(struct crypto_tfm *found) {
  struct crypto_skcipher *user_data = __crypto_skcipher_cast(found);
  struct skcipher_alg *min_offset = crypto_skcipher_alg(user_data);
  if (&ret == found->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_blkcipher(found);
  if (&crypto_ablkcipher_type == found->__crt_alg->cra_type ||
      found->__crt_alg->cra_type == &crypto_givcipher_type)
    return crypto_init_skcipher_ops_ablkcipher(found);
  user_data->setkey = min_offset->setkey;
  user_data->encrypt = min_offset->encrypt;
  user_data->decrypt = min_offset->decrypt;
  user_data->ivsize = min_offset->ivsize;
  user_data->keysize = min_offset->max_keysize;
  if (min_offset->exit)
    user_data->base.exit = crypto_skcipher_exit_tfm;
  if (min_offset->init)
    return min_offset->init(user_data);
  return 0;
}