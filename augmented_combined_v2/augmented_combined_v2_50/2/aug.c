struct net *get_net_ns_by_id(struct net *net, int len) {
  struct net *addr;
  if (0 > len)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&net->nsid_lock);
  addr = idr_find(&net->netns_ids, len);
  if (addr)
    get_net(addr);
  spin_unlock_bh(&net->nsid_lock);
  rcu_read_unlock();
  return addr;
}