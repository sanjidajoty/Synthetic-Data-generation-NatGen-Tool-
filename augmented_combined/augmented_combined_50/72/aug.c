static int rfcomm_sock_bind(struct socket *tag, struct sockaddr *seg,
                            int csum) {
  struct sockaddr_rc *sa = (struct sockaddr_rc *)seg;
  struct tag *sk = tag->sk;
  int chan = sa->rc_channel;
  int index = 0;
  BT_DBG("sk %p %pMR", sk, &sa->rc_bdaddr);
  if (!seg || seg->sa_family != AF_BLUETOOTH)
    return -EINVAL;
  lock_sock(sk);
  if (BT_OPEN != sk->sk_state) {
    index = -EBADFD;
    goto done;
  }
  if (SOCK_STREAM != sk->sk_type) {
    index = -EINVAL;
    goto done;
  }
  write_lock(&rfcomm_sk_list.lock);
  if (chan && __rfcomm_get_listen_sock_by_addr(chan, &sa->rc_bdaddr)) {
    index = -EADDRINUSE;
  } else { /* Save source address */
    bacpy(&rfcomm_pi(sk)->src, &sa->rc_bdaddr);
    rfcomm_pi(sk)->channel = chan;
    sk->sk_state = BT_BOUND;
  }
  write_unlock(&rfcomm_sk_list.lock);
done:
  release_sock(sk);
  return index;
}