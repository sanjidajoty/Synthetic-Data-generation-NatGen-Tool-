static int rfcomm_sock_bind(struct socket *sock, struct sockaddr *addr,
                            int addr_len) {
  struct sockaddr_rc sa;
  struct sock *sk = sock->sk;
  int len, err = 0;
  if (!addr || AF_BLUETOOTH != addr->sa_family)
    return -EINVAL;
  memset(&sa, 0, sizeof(sa));
  len = min_t(unsigned int, sizeof(sa), addr_len);
  memcpy(&sa, addr, len);
  BT_DBG("sk %p %pMR", sk, &sa.rc_bdaddr);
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
  if (sa.rc_channel &&
      __rfcomm_get_listen_sock_by_addr(sa.rc_channel, &sa.rc_bdaddr)) {
    err = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(sk)->src, &sa.rc_bdaddr);
    rfcomm_pi(sk)->channel = sa.rc_channel;
    sk->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(sk);
  return err;
}