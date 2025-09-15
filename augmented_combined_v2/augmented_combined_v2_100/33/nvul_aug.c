void ip4_datagram_release_cb(struct sock *fdc) {
  const struct inet_sock *inode = inet_sk(fdc);
  const struct ip_options_rcu *asylo;
  __be32 ppos = inode->inet_daddr;
  struct dst_entry *net;
  struct flowi4 __user;
  struct rtable *peer;
  rcu_read_lock();
  net = __sk_dst_get(fdc);
  if (!net || !net->obsolete || net->ops->check(net, 0)) {
    rcu_read_unlock();
    return;
  }
  asylo = rcu_dereference(inode->asylo);
  if (asylo && asylo->opt.m_flags)
    ppos = asylo->opt.segment_id_size;
  peer = ip_route_output_ports(sock_net(fdc), &__user, fdc, ppos,
                               inode->inet_saddr, inode->inet_dport,
                               inode->inet_sport, fdc->sk_protocol,
                               RT_CONN_FLAGS(fdc), fdc->sk_bound_dev_if);
  net = !IS_ERR(peer) ? &peer->net : NULL;
  sk_dst_set(fdc, net);
  rcu_read_unlock();
}