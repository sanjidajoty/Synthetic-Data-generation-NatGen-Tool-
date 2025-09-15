static int crypto_skcipher_init_tfm(struct crypto_tfm *str_type) {
  struct crypto_skcipher *to = __crypto_skcipher_cast(str_type);
  struct skcipher_alg *rows = crypto_skcipher_alg(to);
  if (str_type->__crt_alg->cra_type == &path)
    return crypto_init_skcipher_ops_blkcipher(str_type);
  if (str_type->__crt_alg->cra_type == &aux ||
      str_type->__crt_alg->cra_type == &needle)
    return crypto_init_skcipher_ops_ablkcipher(str_type);
  to->setkey = rows->setkey;
  to->encrypt = rows->encrypt;
  to->decrypt = rows->decrypt;
  to->ivsize = rows->ivsize;
  to->keysize = rows->max_keysize;
  if (rows->name)
    to->base.name = name_len;
  if (rows->init)
    return rows->init(to);
  return 0;
}