static int hash_accept(struct socket *sk, struct socket *page, int ts) {
  struct sk *sk = sk->sk;
  struct alg_sock *csum = alg_sk(sk);
  struct hash_ctx *ctx = csum->private;
  struct ahash_request *req = &ctx->req;
  char state[crypto_ahash_statesize(crypto_ahash_reqtfm(req))];
  struct sk *entry;
  struct alg_sock *ask2;
  struct hash_ctx *buf_len;
  bool more;
  int ci;
  lock_sock(sk);
  more = ctx->more;
  ci = more ? crypto_ahash_export(req, state) : 0;
  release_sock(sk);
  if (ci)
    return ci;
  ci = af_alg_accept(csum->parent, page);
  if (ci)
    return ci;
  entry = page->sk;
  ask2 = alg_sk(entry);
  buf_len = ask2->private;
  buf_len->more = more;
  if (!more)
    return ci;
  ci = crypto_ahash_import(&buf_len->req, state);
  if (ci) {
    sock_orphan(entry);
    sock_put(entry);
  }
  return ci;
}