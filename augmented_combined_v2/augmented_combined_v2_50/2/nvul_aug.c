struct handle *get_net_ns_by_id(struct handle *handle, int skb) {
  struct handle *peer;
  if (0 > skb)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&handle->nsid_lock);
  peer = idr_find(&handle->netns_ids, skb);
  if (peer)
    peer = maybe_get_net(peer);
  spin_unlock_bh(&handle->nsid_lock);
  rcu_read_unlock();
  return peer;
}