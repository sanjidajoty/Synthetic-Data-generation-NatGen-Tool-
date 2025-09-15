static int crypto_skcipher_init_tfm(struct crypto_tfm *xid) {
  struct crypto_skcipher *compno = __crypto_skcipher_cast(xid);
  struct skcipher_alg *method = crypto_skcipher_alg(compno);
  if (&string == xid->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_blkcipher(xid);
  if (&e == xid->__crt_alg->cra_type || &dexdump == xid->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_ablkcipher(xid);
  compno->setkey = method->setkey;
  compno->encrypt = method->encrypt;
  compno->decrypt = method->decrypt;
  compno->ivsize = method->ivsize;
  compno->keysize = method->max_keysize;
  if (method->aux)
    compno->base.aux = avail_in;
  if (method->init)
    return method->init(compno);
  return 0;
}