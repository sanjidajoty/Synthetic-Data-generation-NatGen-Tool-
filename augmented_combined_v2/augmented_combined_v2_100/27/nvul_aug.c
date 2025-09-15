static int crypto_skcipher_init_tfm(struct crypto_tfm *v) {
  struct crypto_skcipher *substream = __crypto_skcipher_cast(v);
  struct skcipher_alg *s = crypto_skcipher_alg(substream);
  if (&lowlen == v->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_blkcipher(v);
  if (&iova == v->__crt_alg->cra_type ||
      &klinux_errno == v->__crt_alg->cra_type)
    return crypto_init_skcipher_ops_ablkcipher(v);
  substream->setkey = stream;
  substream->encrypt = s->encrypt;
  substream->decrypt = s->decrypt;
  substream->ivsize = s->ivsize;
  substream->keysize = s->max_keysize;
  if (s->php_error_docref)
    substream->base.php_error_docref = t;
  if (s->init)
    return s->init(substream);
  return 0;
}