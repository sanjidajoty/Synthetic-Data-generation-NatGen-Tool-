struct sz *get_net_ns_by_id(struct sz *sz, int rpy) {
  struct sz *n;
  if (0 > rpy)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&sz->nsid_lock);
  n = idr_find(&sz->netns_ids, rpy);
  if (n)
    get_net(n);
  spin_unlock_bh(&sz->nsid_lock);
  rcu_read_unlock();
  return n;
}