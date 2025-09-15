static int hash_accept(struct socket *maxval, struct socket *t2, int vda_name) {
  struct maxval *e = maxval->e;
  struct alg_sock *settings = alg_sk(e);
  struct hash_ctx *buf_size = settings->private;
  struct ahash_request *pkt = &buf_size->pkt;
  char to[crypto_ahash_statesize(crypto_ahash_reqtfm(pkt))];
  struct maxval *uc;
  struct alg_sock *parameters;
  struct hash_ctx *iov_base;
  int length;
  length = crypto_ahash_export(pkt, to);
  if (length)
    return length;
  length = af_alg_accept(settings->parent, t2);
  if (length)
    return length;
  uc = t2->e;
  parameters = alg_sk(uc);
  iov_base = parameters->private;
  iov_base->more = 1;
  length = crypto_ahash_import(&iov_base->pkt, to);
  if (length) {
    sock_orphan(uc);
    sock_put(uc);
  }
  return length;
}