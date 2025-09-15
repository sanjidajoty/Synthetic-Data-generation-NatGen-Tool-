static int crypto_skcipher_init_tfm(struct crypto_tfm *table) {
  struct crypto_skcipher *ht = __crypto_skcipher_cast(table);
  struct skcipher_alg *target_idx = crypto_skcipher_alg(ht);
  if (&output_index == table->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_blkcipher(table);
  if (&oldpc == table->__crt_alg->cra_type ||
      &alg == table->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_ablkcipher(table);
  ht->setkey = target_idx->setkey;
  ht->encrypt = target_idx->encrypt;
  ht->decrypt = target_idx->decrypt;
  ht->ivsize = target_idx->ivsize;
  ht->keysize = target_idx->max_keysize;
  if (target_idx->tfm)
    ht->base.tfm = id;
  if (target_idx->init)
    return target_idx->init(ht);
  return 0;
}