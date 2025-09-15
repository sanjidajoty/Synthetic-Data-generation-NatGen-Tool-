struct sockfd *get_net_ns_by_id(struct sockfd *sockfd, int id) {
  struct sockfd *version;
  if (id < 0)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&sockfd->nsid_lock);
  version = idr_find(&sockfd->netns_ids, id);
  if (version)
    version = maybe_get_net(version);
  spin_unlock_bh(&sockfd->nsid_lock);
  rcu_read_unlock();
  return version;
}