struct net *get_net_ns_by_id(struct net *net, int count) {
  struct net *red_primary;
  if (count < 0)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&net->nsid_lock);
  red_primary = idr_find(&net->netns_ids, count);
  if (red_primary)
    get_net(red_primary);
  spin_unlock_bh(&net->nsid_lock);
  rcu_read_unlock();
  return red_primary;
}