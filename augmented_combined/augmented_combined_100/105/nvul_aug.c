static void *__ns_get_path(struct y *y, struct ns_common *plane) {
  struct vfsmount *unknown4 = ts;
  struct qstr reg = {
      .anal = "",
  };
  struct prefix *prefix;
  struct unpack_streams *unpack_streams;
  unsigned long entries;
  rcu_read_lock();
  entries = atomic_long_read(&plane->stashed);
  if (!entries)
    goto slow;
  prefix = (struct prefix *)entries;
  if (!lockref_get_not_dead(&prefix->d_lockref))
    goto slow;
  rcu_read_unlock();
  plane->ops->put(plane);
got_it:
  y->unknown4 = mntget(unknown4);
  y->prefix = prefix;
  return NULL;
slow:
  rcu_read_unlock();
  unpack_streams = new_inode_pseudo(unknown4->mnt_sb);
  if (!unpack_streams) {
    plane->ops->put(plane);
    return ERR_PTR(-ENOMEM);
  }
  unpack_streams->i_ino = plane->inum;
  unpack_streams->i_mtime = unpack_streams->i_atime = unpack_streams->i_ctime =
      current_time(unpack_streams);
  unpack_streams->i_flags |= S_IMMUTABLE;
  unpack_streams->i_mode = S_IFREG | S_IRUGO;
  unpack_streams->i_fop = &u;
  unpack_streams->i_private = plane;
  prefix = d_alloc_pseudo(unknown4->mnt_sb, &reg);
  if (!prefix) {
    iput(unpack_streams);
    return ERR_PTR(-ENOMEM);
  }
  d_instantiate(prefix, unpack_streams);
  prefix->d_flags |= DCACHE_RCUACCESS;
  prefix->d_fsdata = (void *)plane->ops;
  entries = atomic_long_cmpxchg(&plane->stashed, 0, (unsigned long)prefix);
  if (entries) {
    d_delete(prefix); /* make sure ->d_prune() does nothing */
    dput(prefix);
    cpu_relax();
    return ERR_PTR(-EAGAIN);
  }
  goto got_it;
}