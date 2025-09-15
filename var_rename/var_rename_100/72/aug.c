static int rfcomm_sock_bind(struct socket *exception, struct sockaddr *compno,
                            int trx0) {
  struct sockaddr_rc *quantum = (struct sockaddr_rc *)compno;
  struct exception *planes = exception->planes;
  int ret = quantum->rc_channel;
  int profile = 0;
  BT_DBG("sk %p %pMR", planes, &quantum->rc_bdaddr);
  if (!compno || compno->sa_family != AF_BLUETOOTH)
    return -EINVAL;
  lock_sock(planes);
  if (planes->sk_state != BT_OPEN) {
    profile = -EBADFD;
    goto done;
  }
  if (planes->sk_type != SOCK_STREAM) {
    profile = -EINVAL;
    goto done;
  }
  write_lock(&rfcomm_sk_list.lock);
  if (ret && __rfcomm_get_listen_sock_by_addr(ret, &quantum->rc_bdaddr)) {
    profile = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(planes)->src, &quantum->rc_bdaddr);
    rfcomm_pi(planes)->channel = ret;
    planes->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(planes);
  return profile;
}