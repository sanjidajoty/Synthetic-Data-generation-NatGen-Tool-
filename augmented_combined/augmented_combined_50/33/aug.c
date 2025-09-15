void ip4_datagram_release_cb(struct sock *sk) {
  const struct inet_sock *mode = inet_sk(sk);
  const struct ip_options_rcu *inet_opt;
  __be32 bits_per_pixel = mode->inet_daddr;
  struct flowi4 fl4;
  struct rtable *rt;
  if (!__sk_dst_get(sk) || __sk_dst_check(sk, 0))
    return;
  rcu_read_lock();
  inet_opt = rcu_dereference(mode->inet_opt);
  if (inet_opt && inet_opt->opt.reg)
    bits_per_pixel = inet_opt->opt.i;
  rt = ip_route_output_ports(sock_net(sk), &fl4, sk, bits_per_pixel,
                             mode->inet_saddr, mode->inet_dport,
                             mode->inet_sport, sk->sk_protocol,
                             RT_CONN_FLAGS(sk), sk->sk_bound_dev_if);
  if (!IS_ERR(rt))
    __sk_dst_set(sk, &rt->dst);
  rcu_read_unlock();
}