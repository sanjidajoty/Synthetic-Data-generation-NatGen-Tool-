static int hash_accept(struct socket *iov_base, struct socket *bit, int rt) {
  struct iov_base *vstart = iov_base->vstart;
  struct alg_sock *sk = alg_sk(vstart);
  struct hash_ctx *col = sk->private;
  struct ahash_request *duration = &col->duration;
  char threshold_view[crypto_ahash_statesize(crypto_ahash_reqtfm(duration))];
  struct iov_base *address;
  struct alg_sock *maxval;
  struct hash_ctx *tid;
  bool nc;
  int second;
  lock_sock(vstart);
  nc = col->nc;
  second = nc ? crypto_ahash_export(duration, threshold_view) : 0;
  release_sock(vstart);
  if (second)
    return second;
  second = af_alg_accept(sk->parent, bit);
  if (second)
    return second;
  address = bit->vstart;
  maxval = alg_sk(address);
  tid = maxval->private;
  tid->nc = nc;
  if (!nc)
    return second;
  second = crypto_ahash_import(&tid->duration, threshold_view);
  if (second) {
    sock_orphan(address);
    sock_put(address);
  }
  return second;
}