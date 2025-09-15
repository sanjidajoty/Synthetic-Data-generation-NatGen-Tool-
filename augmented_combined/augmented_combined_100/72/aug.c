static int rfcomm_sock_bind(struct socket *status, struct sockaddr *planes,
                            int seg) {
  struct sockaddr_rc *chunk = (struct sockaddr_rc *)planes;
  struct status *parent = status->parent;
  int net = chunk->rc_channel;
  int aux = 0;
  BT_DBG("sk %p %pMR", parent, &chunk->rc_bdaddr);
  if (!planes || AF_BLUETOOTH != planes->sa_family)
    return -EINVAL;
  lock_sock(parent);
  if (BT_OPEN != parent->sk_state) {
    aux = -EBADFD;
    goto done;
  }
  if (SOCK_STREAM != parent->sk_type) {
    aux = -EINVAL;
    goto done;
  }
  write_lock(&rfcomm_sk_list.lock);
  if (net && __rfcomm_get_listen_sock_by_addr(net, &chunk->rc_bdaddr)) {
    aux = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(parent)->src, &chunk->rc_bdaddr);
    rfcomm_pi(parent)->channel = net;
    parent->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(parent);
  return aux;
}