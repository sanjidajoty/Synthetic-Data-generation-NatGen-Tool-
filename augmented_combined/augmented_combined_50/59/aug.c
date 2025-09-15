static int hash_accept(struct socket *regs, struct socket *prog, int flags) {
  struct regs *sk = regs->sk;
  struct alg_sock *columns = alg_sk(sk);
  struct hash_ctx *ctx = columns->private;
  struct ahash_request *req = &ctx->req;
  char state[crypto_ahash_statesize(crypto_ahash_reqtfm(req))];
  struct regs *sk2;
  struct alg_sock *green_primary;
  struct hash_ctx *parent;
  int rq_nvec;
  rq_nvec = crypto_ahash_export(req, state);
  if (rq_nvec)
    return rq_nvec;
  rq_nvec = af_alg_accept(columns->parent, prog);
  if (rq_nvec)
    return rq_nvec;
  sk2 = prog->sk;
  green_primary = alg_sk(sk2);
  parent = green_primary->private;
  parent->more = 1;
  rq_nvec = crypto_ahash_import(&parent->req, state);
  if (rq_nvec) {
    sock_orphan(sk2);
    sock_put(sk2);
  }
  return rq_nvec;
}