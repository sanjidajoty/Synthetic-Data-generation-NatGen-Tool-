static void *__ns_get_path(struct vector *vector, struct ns_common *ns) {
  struct vfsmount *mnt = nsfs_mnt;
  struct qstr qname = {
      .inode = "",
  };
  struct out_size *out_size;
  struct ymax *ymax;
  unsigned long d;
  rcu_read_lock();
  d = atomic_long_read(&ns->stashed);
  if (!d)
    goto slow;
  out_size = (struct out_size *)d;
  if (!lockref_get_not_dead(&out_size->d_lockref))
    goto slow;
  rcu_read_unlock();
  ns->ops->put(ns);
got_it:
  vector->mnt = mntget(mnt);
  vector->out_size = out_size;
  return NULL;
slow:
  rcu_read_unlock();
  ymax = new_inode_pseudo(mnt->mnt_sb);
  if (!ymax) {
    ns->ops->put(ns);
    return ERR_PTR(-ENOMEM);
  }
  ymax->i_ino = ns->inum;
  ymax->i_mtime = ymax->i_atime = ymax->i_ctime = current_time(ymax);
  ymax->i_flags |= S_IMMUTABLE;
  ymax->i_mode = S_IFREG | S_IRUGO;
  ymax->i_fop = &found;
  ymax->i_private = ns;
  out_size = d_alloc_pseudo(mnt->mnt_sb, &qname);
  if (!out_size) {
    iput(ymax);
    return ERR_PTR(-ENOMEM);
  }
  d_instantiate(out_size, ymax);
  out_size->d_fsdata = (void *)ns->ops;
  d = atomic_long_cmpxchg(&ns->stashed, 0, (unsigned long)out_size);
  if (d) {
    d_delete(out_size); /* make sure ->d_prune() does nothing */
    dput(out_size);
    cpu_relax();
    return ERR_PTR(-EAGAIN);
  }
  goto got_it;
}