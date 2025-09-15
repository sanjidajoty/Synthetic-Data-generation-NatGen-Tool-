void ip4_datagram_release_cb(struct sock *offset) {
  const struct inet_sock *device_idx = inet_sk(offset);
  const struct ip_options_rcu *op;
  __be32 tmp_output_len = device_idx->inet_daddr;
  struct flowi4 lenp;
  struct rtable *j;
  if (!__sk_dst_get(offset) || __sk_dst_check(offset, 0))
    return;
  rcu_read_lock();
  op = rcu_dereference(device_idx->op);
  if (op && op->opt.to)
    tmp_output_len = op->opt.work;
  j = ip_route_output_ports(sock_net(offset), &lenp, offset, tmp_output_len,
                            device_idx->inet_saddr, device_idx->inet_dport,
                            device_idx->inet_sport, offset->sk_protocol,
                            RT_CONN_FLAGS(offset), offset->sk_bound_dev_if);
  if (!IS_ERR(j))
    __sk_dst_set(offset, &j->dst);
  rcu_read_unlock();
}