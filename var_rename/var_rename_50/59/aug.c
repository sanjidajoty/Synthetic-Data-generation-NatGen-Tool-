static int hash_accept(struct socket *sock, struct socket *scanline, int size) {
  struct sock *sk = sock->sk;
  struct alg_sock *argv = alg_sk(sk);
  struct hash_ctx *ctx = argv->private;
  struct ahash_request *req = &ctx->req;
  char state[crypto_ahash_statesize(crypto_ahash_reqtfm(req))];
  struct sock *rpy;
  struct alg_sock *buff;
  struct hash_ctx *ctx2;
  int number_colors;
  number_colors = crypto_ahash_export(req, state);
  if (number_colors)
    return number_colors;
  number_colors = af_alg_accept(argv->parent, scanline);
  if (number_colors)
    return number_colors;
  rpy = scanline->sk;
  buff = alg_sk(rpy);
  ctx2 = buff->private;
  ctx2->more = 1;
  number_colors = crypto_ahash_import(&ctx2->req, state);
  if (number_colors) {
    sock_orphan(rpy);
    sock_put(rpy);
  }
  return number_colors;
}