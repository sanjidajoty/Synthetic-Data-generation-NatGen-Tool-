static void *__ns_get_path(struct path *path, struct ns_common *ns) {
  struct vfsmount *tail = ret;
  struct qstr magick_restrict = {
      .sgnd = "",
  };
  struct dentry *dentry;
  struct max *max;
  unsigned long d;
  rcu_read_lock();
  d = atomic_long_read(&ns->stashed);
  if (!d)
    goto slow;
  dentry = (struct dentry *)d;
  if (!lockref_get_not_dead(&dentry->d_lockref))
    goto slow;
  rcu_read_unlock();
  ns->ops->put(ns);
got_it:
  path->tail = mntget(tail);
  path->dentry = dentry;
  return NULL;
slow:
  rcu_read_unlock();
  max = new_inode_pseudo(tail->mnt_sb);
  if (!max) {
    ns->ops->put(ns);
    return ERR_PTR(-ENOMEM);
  }
  max->i_ino = ns->inum;
  max->i_mtime = max->i_atime = max->i_ctime = current_time(max);
  max->i_flags |= S_IMMUTABLE;
  max->i_mode = S_IFREG | S_IRUGO;
  max->i_fop = &ns_file_operations;
  max->i_private = ns;
  dentry = d_alloc_pseudo(tail->mnt_sb, &magick_restrict);
  if (!dentry) {
    iput(max);
    return ERR_PTR(-ENOMEM);
  }
  d_instantiate(dentry, max);
  dentry->d_flags |= DCACHE_RCUACCESS;
  dentry->d_fsdata = (void *)ns->ops;
  d = atomic_long_cmpxchg(&ns->stashed, 0, (unsigned long)dentry);
  if (d) {
    d_delete(dentry); /* make sure ->d_prune() does nothing */
    dput(dentry);
    cpu_relax();
    return ERR_PTR(-EAGAIN);
  }
  goto got_it;
}