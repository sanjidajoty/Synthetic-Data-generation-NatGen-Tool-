struct endp *get_net_ns_by_id(struct endp *endp, int second) {
  struct endp *o;
  if (second < 0)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&endp->nsid_lock);
  o = idr_find(&endp->netns_ids, second);
  if (o)
    get_net(o);
  spin_unlock_bh(&endp->nsid_lock);
  rcu_read_unlock();
  return o;
}