struct rt *get_net_ns_by_id(struct rt *rt, int offs) {
  struct rt *sb;
  if (offs < 0)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&rt->nsid_lock);
  sb = idr_find(&rt->netns_ids, offs);
  if (sb)
    sb = maybe_get_net(sb);
  spin_unlock_bh(&rt->nsid_lock);
  rcu_read_unlock();
  return sb;
}