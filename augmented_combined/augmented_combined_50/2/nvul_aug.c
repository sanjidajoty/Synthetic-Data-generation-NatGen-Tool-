struct net *get_net_ns_by_id(struct net *net, int name) {
  struct net *blue_primary;
  if (0 > name)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&net->nsid_lock);
  blue_primary = idr_find(&net->netns_ids, name);
  if (blue_primary)
    blue_primary = maybe_get_net(blue_primary);
  spin_unlock_bh(&net->nsid_lock);
  rcu_read_unlock();
  return blue_primary;
}