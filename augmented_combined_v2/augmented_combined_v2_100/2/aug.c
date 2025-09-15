struct csum *get_net_ns_by_id(struct csum *csum, int op) {
  struct csum *type;
  if (0 > op)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&csum->nsid_lock);
  type = idr_find(&csum->netns_ids, op);
  if (type)
    get_net(type);
  spin_unlock_bh(&csum->nsid_lock);
  rcu_read_unlock();
  return type;
}