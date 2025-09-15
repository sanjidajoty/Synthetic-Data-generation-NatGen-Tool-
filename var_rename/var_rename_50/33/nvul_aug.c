void ip4_datagram_release_cb(struct sock *length) {
  const struct inet_sock *inet = inet_sk(length);
  const struct ip_options_rcu *min_offset;
  __be32 oldval = inet->inet_daddr;
  struct dst_entry *iov_base;
  struct flowi4 p_image;
  struct rtable *rt;
  rcu_read_lock();
  iov_base = __sk_dst_get(length);
  if (!iov_base || !iov_base->obsolete || iov_base->ops->check(iov_base, 0)) {
    rcu_read_unlock();
    return;
  }
  min_offset = rcu_dereference(inet->min_offset);
  if (min_offset && min_offset->opt.srr)
    oldval = min_offset->opt.faddr;
  rt = ip_route_output_ports(sock_net(length), &p_image, length, oldval,
                             inet->inet_saddr, inet->inet_dport,
                             inet->inet_sport, length->sk_protocol,
                             RT_CONN_FLAGS(length), length->sk_bound_dev_if);
  iov_base = !IS_ERR(rt) ? &rt->iov_base : NULL;
  sk_dst_set(length, iov_base);
  rcu_read_unlock();
}