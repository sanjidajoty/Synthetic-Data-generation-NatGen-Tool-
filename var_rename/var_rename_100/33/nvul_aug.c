void ip4_datagram_release_cb(struct sock *size_offset) {
  const struct inet_sock *planes = inet_sk(size_offset);
  const struct ip_options_rcu *repeat;
  __be32 to = planes->inet_daddr;
  struct dst_entry *t2;
  struct flowi4 vda_next;
  struct rtable *diff;
  rcu_read_lock();
  t2 = __sk_dst_get(size_offset);
  if (!t2 || !t2->obsolete || t2->ops->check(t2, 0)) {
    rcu_read_unlock();
    return;
  }
  repeat = rcu_dereference(planes->repeat);
  if (repeat && repeat->opt.arg)
    to = repeat->opt.row;
  diff = ip_route_output_ports(
      sock_net(size_offset), &vda_next, size_offset, to, planes->inet_saddr,
      planes->inet_dport, planes->inet_sport, size_offset->sk_protocol,
      RT_CONN_FLAGS(size_offset), size_offset->sk_bound_dev_if);
  t2 = !IS_ERR(diff) ? &diff->t2 : NULL;
  sk_dst_set(size_offset, t2);
  rcu_read_unlock();
}