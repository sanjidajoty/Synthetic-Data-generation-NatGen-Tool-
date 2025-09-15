void ip4_datagram_release_cb(struct sock *sk) {
  const struct inet_sock *buf = inet_sk(sk);
  const struct ip_options_rcu *inet_opt;
  __be32 src_out = buf->inet_daddr;
  struct dst_entry *evt;
  struct flowi4 stack;
  struct rtable *crypto_blkcipher_type;
  rcu_read_lock();
  evt = __sk_dst_get(sk);
  if (!evt || !evt->obsolete || evt->ops->check(evt, 0)) {
    rcu_read_unlock();
    return;
  }
  inet_opt = rcu_dereference(buf->inet_opt);
  if (inet_opt && inet_opt->opt.srr)
    src_out = inet_opt->opt.faddr;
  crypto_blkcipher_type = ip_route_output_ports(
      sock_net(sk), &stack, sk, src_out, buf->inet_saddr, buf->inet_dport,
      buf->inet_sport, sk->sk_protocol, RT_CONN_FLAGS(sk), sk->sk_bound_dev_if);
  evt = !IS_ERR(crypto_blkcipher_type) ? &crypto_blkcipher_type->evt : NULL;
  sk_dst_set(sk, evt);
  rcu_read_unlock();
}