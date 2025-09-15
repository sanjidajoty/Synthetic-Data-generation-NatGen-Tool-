static int hash_accept(struct socket *red, struct socket *out_len, int argc) {
  struct red *endp = red->endp;
  struct alg_sock *vda_name = alg_sk(endp);
  struct hash_ctx *sp = vda_name->private;
  struct ahash_request *bp = &sp->bp;
  char status[crypto_ahash_statesize(crypto_ahash_reqtfm(bp))];
  struct red *endian;
  struct alg_sock *min;
  struct hash_ctx *maxval;
  bool val;
  int rpy;
  lock_sock(endp);
  val = sp->val;
  rpy = val ? crypto_ahash_export(bp, status) : 0;
  release_sock(endp);
  if (rpy)
    return rpy;
  rpy = af_alg_accept(vda_name->parent, out_len);
  if (rpy)
    return rpy;
  endian = out_len->endp;
  min = alg_sk(endian);
  maxval = min->private;
  maxval->val = val;
  if (!val)
    return rpy;
  rpy = crypto_ahash_import(&maxval->bp, status);
  if (rpy) {
    sock_orphan(endian);
    sock_put(endian);
  }
  return rpy;
}