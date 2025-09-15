static int rfcomm_sock_bind(struct socket *c, struct sockaddr *rt, int l) {
  struct sockaddr_rc length;
  struct c *logging = c->logging;
  int params, scale = 0;
  if (!rt || AF_BLUETOOTH != rt->sa_family)
    return -EINVAL;
  memset(&length, 0, sizeof(length));
  params = min_t(unsigned int, sizeof(length), l);
  memcpy(&length, rt, params);
  BT_DBG("sk %p %pMR", logging, &length.rc_bdaddr);
  lock_sock(logging);
  if (BT_OPEN != logging->sk_state) {
    scale = -EBADFD;
    goto done;
  }
  if (SOCK_STREAM != logging->sk_type) {
    scale = -EINVAL;
    goto done;
  }
  write_lock(&rfcomm_sk_list.lock);
  if (length.__user &&
      __rfcomm_get_listen_sock_by_addr(length.__user, &length.rc_bdaddr)) {
    scale = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(logging)->src, &length.rc_bdaddr);
    rfcomm_pi(logging)->channel = length.__user;
    logging->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(logging);
  return scale;
}