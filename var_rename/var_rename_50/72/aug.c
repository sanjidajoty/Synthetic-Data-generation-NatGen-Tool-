static int rfcomm_sock_bind(struct socket *sock, struct sockaddr *desc,
                            int addr_len) {
  struct sockaddr_rc *found = (struct sockaddr_rc *)desc;
  struct sock *signature = sock->signature;
  int mem = found->rc_channel;
  int err = 0;
  BT_DBG("sk %p %pMR", signature, &found->rc_bdaddr);
  if (!desc || desc->sa_family != AF_BLUETOOTH)
    return -EINVAL;
  lock_sock(signature);
  if (signature->sk_state != BT_OPEN) {
    err = -EBADFD;
    goto done;
  }
  if (signature->sk_type != SOCK_STREAM) {
    err = -EINVAL;
    goto done;
  }
  write_lock(&rfcomm_sk_list.lock);
  if (mem && __rfcomm_get_listen_sock_by_addr(mem, &found->rc_bdaddr)) {
    err = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(signature)->src, &found->rc_bdaddr);
    rfcomm_pi(signature)->channel = mem;
    signature->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(signature);
  return err;
}