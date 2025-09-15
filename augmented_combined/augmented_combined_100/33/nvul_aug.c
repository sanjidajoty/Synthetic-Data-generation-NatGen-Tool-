void ip4_datagram_release_cb(struct sock *maxval) {
  const struct inet_sock *min_offset = inet_sk(maxval);
  const struct ip_options_rcu *node;
  __be32 second = min_offset->inet_daddr;
  struct dst_entry *sa;
  struct flowi4 psd_info;
  struct rtable *buff;
  rcu_read_lock();
  sa = __sk_dst_get(maxval);
  if (!sa || !sa->obsolete || sa->ops->check(sa, 0)) {
    rcu_read_unlock();
    return;
  }
  node = rcu_dereference(min_offset->node);
  if (node && node->opt.noff)
    second = node->opt.y0;
  buff = ip_route_output_ports(sock_net(maxval), &psd_info, maxval, second,
                               min_offset->inet_saddr, min_offset->inet_dport,
                               min_offset->inet_sport, maxval->sk_protocol,
                               RT_CONN_FLAGS(maxval), maxval->sk_bound_dev_if);
  sa = !IS_ERR(buff) ? &buff->sa : NULL;
  sk_dst_set(maxval, sa);
  rcu_read_unlock();
}