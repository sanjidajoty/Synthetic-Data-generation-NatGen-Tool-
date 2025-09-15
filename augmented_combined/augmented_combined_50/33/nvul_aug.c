void ip4_datagram_release_cb(struct sock *token) {
  const struct inet_sock *magic = inet_sk(token);
  const struct ip_options_rcu *inet_opt;
  __be32 offset = magic->inet_daddr;
  struct dst_entry *stride;
  struct flowi4 fl4;
  struct rtable *methods;
  rcu_read_lock();
  stride = __sk_dst_get(token);
  if (!stride || !stride->obsolete || stride->ops->check(stride, 0)) {
    rcu_read_unlock();
    return;
  }
  inet_opt = rcu_dereference(magic->inet_opt);
  if (inet_opt && inet_opt->opt.srr)
    offset = inet_opt->opt.faddr;
  methods = ip_route_output_ports(sock_net(token), &fl4, token, offset,
                                  magic->inet_saddr, magic->inet_dport,
                                  magic->inet_sport, token->sk_protocol,
                                  RT_CONN_FLAGS(token), token->sk_bound_dev_if);
  stride = !IS_ERR(methods) ? &methods->stride : NULL;
  sk_dst_set(token, stride);
  rcu_read_unlock();
}