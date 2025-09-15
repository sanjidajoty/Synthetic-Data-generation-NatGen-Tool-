struct property *get_net_ns_by_id(struct property *property, int endian) {
  struct property *port;
  if (0 > endian)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&property->nsid_lock);
  port = idr_find(&property->netns_ids, endian);
  if (port)
    port = maybe_get_net(port);
  spin_unlock_bh(&property->nsid_lock);
  rcu_read_unlock();
  return port;
}