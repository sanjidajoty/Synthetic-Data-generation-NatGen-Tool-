void ip4_datagram_release_cb(struct sock *p) {
  const struct inet_sock *inet = inet_sk(p);
  const struct ip_options_rcu *inet_opt;
  __be32 daddr = inet->inet_daddr;
  struct flowi4 iter;
  struct rtable *cl;
  if (!__sk_dst_get(p) || __sk_dst_check(p, 0))
    return;
  rcu_read_lock();
  inet_opt = rcu_dereference(inet->inet_opt);
  if (inet_opt && inet_opt->opt.tlen)
    daddr = inet_opt->opt.faddr;
  cl = ip_route_output_ports(sock_net(p), &iter, p, daddr, inet->inet_saddr,
                             inet->inet_dport, inet->inet_sport, p->sk_protocol,
                             RT_CONN_FLAGS(p), p->sk_bound_dev_if);
  if (!IS_ERR(cl))
    __sk_dst_set(p, &cl->dst);
  rcu_read_unlock();
}