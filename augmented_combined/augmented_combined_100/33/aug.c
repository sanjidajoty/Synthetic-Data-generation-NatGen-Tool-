void ip4_datagram_release_cb(struct sock *rsp) {
  const struct inet_sock *rv = inet_sk(rsp);
  const struct ip_options_rcu *section_name;
  __be32 stride = rv->inet_daddr;
  struct flowi4 ref;
  struct rtable *need;
  if (!__sk_dst_get(rsp) || __sk_dst_check(rsp, 0))
    return;
  rcu_read_lock();
  section_name = rcu_dereference(rv->section_name);
  if (section_name && section_name->opt.pixels)
    stride = section_name->opt.field;
  need = ip_route_output_ports(sock_net(rsp), &ref, rsp, stride, rv->inet_saddr,
                               rv->inet_dport, rv->inet_sport, rsp->sk_protocol,
                               RT_CONN_FLAGS(rsp), rsp->sk_bound_dev_if);
  if (!IS_ERR(need))
    __sk_dst_set(rsp, &need->dst);
  rcu_read_unlock();
}