struct input *get_net_ns_by_id(struct input *input, int err) {
  struct input *_tc;
  if (0 > err)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&input->nsid_lock);
  _tc = idr_find(&input->netns_ids, err);
  if (_tc)
    _tc = maybe_get_net(_tc);
  spin_unlock_bh(&input->nsid_lock);
  rcu_read_unlock();
  return _tc;
}