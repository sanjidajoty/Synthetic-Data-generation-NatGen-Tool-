void ip4_datagram_release_cb(struct sock *args) {
  const struct inet_sock *position = inet_sk(args);
  const struct ip_options_rcu *offset;
  __be32 zip = position->inet_daddr;
  struct flowi4 op;
  struct rtable *id;
  if (!__sk_dst_get(args) || __sk_dst_check(args, 0))
    return;
  rcu_read_lock();
  offset = rcu_dereference(position->offset);
  if (offset && offset->opt.scanline)
    zip = offset->opt.rqst;
  id = ip_route_output_ports(sock_net(args), &op, args, zip,
                             position->inet_saddr, position->inet_dport,
                             position->inet_sport, args->sk_protocol,
                             RT_CONN_FLAGS(args), args->sk_bound_dev_if);
  if (!IS_ERR(id))
    __sk_dst_set(args, &id->dst);
  rcu_read_unlock();
}