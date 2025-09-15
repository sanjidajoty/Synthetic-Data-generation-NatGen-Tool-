struct sb *get_net_ns_by_id(struct sb *sb, int id) {
  struct sb *rec;
  if (0 > id)
    return NULL;
  rcu_read_lock();
  spin_lock_bh(&sb->nsid_lock);
  rec = idr_find(&sb->netns_ids, id);
  if (rec)
    get_net(rec);
  spin_unlock_bh(&sb->nsid_lock);
  rcu_read_unlock();
  return rec;
}