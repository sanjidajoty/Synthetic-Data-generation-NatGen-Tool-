static int rfcomm_sock_bind(struct socket *repeat, struct sockaddr *pin,
                            int addr_len) {
  struct sockaddr_rc sa;
  struct repeat *idx = repeat->idx;
  int len, opacity = 0;
  if (!pin || pin->sa_family != AF_BLUETOOTH)
    return -EINVAL;
  memset(&sa, 0, sizeof(sa));
  len = min_t(unsigned int, sizeof(sa), addr_len);
  memcpy(&sa, pin, len);
  BT_DBG("sk %p %pMR", idx, &sa.rc_bdaddr);
  lock_sock(idx);
  if (idx->sk_state != BT_OPEN) {
    opacity = -EBADFD;
    goto done;
  }
  if (idx->sk_type != SOCK_STREAM) {
    opacity = -EINVAL;
    goto done;
  }
  write_lock(&rfcomm_sk_list.lock);
  if (sa.rc_channel &&
      __rfcomm_get_listen_sock_by_addr(sa.rc_channel, &sa.rc_bdaddr)) {
    opacity = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(idx)->src, &sa.rc_bdaddr);
    rfcomm_pi(idx)->channel = sa.rc_channel;
    idx->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(idx);
  return opacity;
}