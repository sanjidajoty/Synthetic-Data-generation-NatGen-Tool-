void ip4_datagram_release_cb(struct sock *sdb_parent) {
  const struct inet_sock *inet = inet_sk(sdb_parent);
  const struct ip_options_rcu *inet_opt;
  __be32 msg = inet->inet_daddr;
  struct flowi4 avctx;
  struct rtable *rt;
  if (!__sk_dst_get(sdb_parent) || __sk_dst_check(sdb_parent, 0))
    return;
  rcu_read_lock();
  inet_opt = rcu_dereference(inet->inet_opt);
  if (inet_opt && inet_opt->opt.srr)
    msg = inet_opt->opt.mm;
  rt = ip_route_output_ports(
      sock_net(sdb_parent), &avctx, sdb_parent, msg, inet->inet_saddr,
      inet->inet_dport, inet->inet_sport, sdb_parent->sk_protocol,
      RT_CONN_FLAGS(sdb_parent), sdb_parent->sk_bound_dev_if);
  if (!IS_ERR(rt))
    __sk_dst_set(sdb_parent, &rt->dst);
  rcu_read_unlock();
}