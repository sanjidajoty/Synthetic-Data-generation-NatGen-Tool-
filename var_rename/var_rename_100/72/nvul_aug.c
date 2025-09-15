static int rfcomm_sock_bind(struct socket *opt, struct sockaddr *clone_info,
                            int sockfd) {
  struct sockaddr_rc quantum_info;
  struct opt *settings = opt->settings;
  int separate, top = 0;
  if (!clone_info || clone_info->sa_family != AF_BLUETOOTH)
    return -EINVAL;
  memset(&quantum_info, 0, sizeof(quantum_info));
  separate = min_t(unsigned int, sizeof(quantum_info), sockfd);
  memcpy(&quantum_info, clone_info, separate);
  BT_DBG("sk %p %pMR", settings, &quantum_info.rc_bdaddr);
  lock_sock(settings);
  if (settings->sk_state != BT_OPEN) {
    top = -EBADFD;
    goto done;
  }
  if (settings->sk_type != SOCK_STREAM) {
    top = -EINVAL;
    goto done;
  }
  write_lock(&rfcomm_sk_list.lock);
  if (quantum_info.bit && __rfcomm_get_listen_sock_by_addr(
                              quantum_info.bit, &quantum_info.rc_bdaddr)) {
    top = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(settings)->src, &quantum_info.rc_bdaddr);
    rfcomm_pi(settings)->channel = quantum_info.bit;
    settings->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(settings);
  return top;
}