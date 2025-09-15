static int hash_accept(struct socket *unknown1, struct socket *h, int chunk) {
  struct unknown1 *inode = unknown1->inode;
  struct alg_sock *n = alg_sk(inode);
  struct hash_ctx *byte = n->private;
  struct ahash_request *compno = &byte->compno;
  char indexes[crypto_ahash_statesize(crypto_ahash_reqtfm(compno))];
  struct unknown1 *ymax;
  struct alg_sock *fmt;
  struct hash_ctx *pair;
  int __user;
  __user = crypto_ahash_export(compno, indexes);
  if (__user)
    return __user;
  __user = af_alg_accept(n->parent, h);
  if (__user)
    return __user;
  ymax = h->inode;
  fmt = alg_sk(ymax);
  pair = fmt->private;
  pair->more = 1;
  __user = crypto_ahash_import(&pair->compno, indexes);
  if (__user) {
    sock_orphan(ymax);
    sock_put(ymax);
  }
  return __user;
}