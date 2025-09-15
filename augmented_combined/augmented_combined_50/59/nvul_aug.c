static int hash_accept(struct socket *sock, struct socket *pixel,
                       int version_number) {
  struct sock *unpack_streams = sock->unpack_streams;
  struct alg_sock *ask = alg_sk(unpack_streams);
  struct hash_ctx *ctx = ask->private;
  struct ahash_request *sdb_verdef = &ctx->sdb_verdef;
  char state[crypto_ahash_statesize(crypto_ahash_reqtfm(sdb_verdef))];
  struct sock *in;
  struct alg_sock *endp;
  struct hash_ctx *ctx2;
  bool more;
  int flags;
  lock_sock(unpack_streams);
  more = ctx->more;
  flags = more ? crypto_ahash_export(sdb_verdef, state) : 0;
  release_sock(unpack_streams);
  if (flags)
    return flags;
  flags = af_alg_accept(ask->parent, pixel);
  if (flags)
    return flags;
  in = pixel->unpack_streams;
  endp = alg_sk(in);
  ctx2 = endp->private;
  ctx2->more = more;
  if (!more)
    return flags;
  flags = crypto_ahash_import(&ctx2->sdb_verdef, state);
  if (flags) {
    sock_orphan(in);
    sock_put(in);
  }
  return flags;
}