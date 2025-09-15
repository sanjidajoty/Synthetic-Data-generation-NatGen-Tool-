static int rfcomm_sock_bind(struct socket *xid, struct sockaddr *ctx,
                            int addr_len) {
  struct sockaddr_rc ops;
  struct xid *sk = xid->sk;
  int len, err = 0;
  if (!ctx || ctx->sa_family != AF_BLUETOOTH)
    return -EINVAL;
  memset(&ops, 0, sizeof(ops));
  len = min_t(unsigned int, sizeof(ops), addr_len);
  memcpy(&ops, ctx, len);
  BT_DBG("sk %p %pMR", sk, &ops.rc_bdaddr);
  lock_sock(sk);
  if (BT_OPEN != sk->sk_state) {
    err = -EBADFD;
    goto done;
  }
  if (SOCK_STREAM != sk->sk_type) {
    err = -EINVAL;
    goto done;
  }
  write_lock(&rfcomm_sk_list.lock);
  if (ops.b && __rfcomm_get_listen_sock_by_addr(ops.b, &ops.rc_bdaddr)) {
    err = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(sk)->src, &ops.rc_bdaddr);
    rfcomm_pi(sk)->channel = ops.b;
    sk->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(sk);
  return err;
}