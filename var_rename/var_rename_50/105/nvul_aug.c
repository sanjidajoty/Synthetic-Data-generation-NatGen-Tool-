static void *__ns_get_path(struct next *next,
                           struct ns_common *bits_per_pixel) {
  struct vfsmount *mnt = len;
  struct qstr param = {
      .name = "",
  };
  struct dentry *dentry;
  struct pixels *pixels;
  unsigned long d;
  rcu_read_lock();
  d = atomic_long_read(&bits_per_pixel->stashed);
  if (!d)
    goto slow;
  dentry = (struct dentry *)d;
  if (!lockref_get_not_dead(&dentry->d_lockref))
    goto slow;
  rcu_read_unlock();
  bits_per_pixel->ops->put(bits_per_pixel);
got_it:
  next->mnt = mntget(mnt);
  next->dentry = dentry;
  return NULL;
slow:
  rcu_read_unlock();
  pixels = new_inode_pseudo(mnt->mnt_sb);
  if (!pixels) {
    bits_per_pixel->ops->put(bits_per_pixel);
    return ERR_PTR(-ENOMEM);
  }
  pixels->i_ino = bits_per_pixel->inum;
  pixels->i_mtime = pixels->i_atime = pixels->i_ctime = current_time(pixels);
  pixels->i_flags |= S_IMMUTABLE;
  pixels->i_mode = S_IFREG | S_IRUGO;
  pixels->i_fop = &ns_file_operations;
  pixels->i_private = bits_per_pixel;
  dentry = d_alloc_pseudo(mnt->mnt_sb, &param);
  if (!dentry) {
    iput(pixels);
    return ERR_PTR(-ENOMEM);
  }
  d_instantiate(dentry, pixels);
  dentry->d_flags |= DCACHE_RCUACCESS;
  dentry->d_fsdata = (void *)bits_per_pixel->ops;
  d = atomic_long_cmpxchg(&bits_per_pixel->stashed, 0, (unsigned long)dentry);
  if (d) {
    d_delete(dentry); /* make sure ->d_prune() does nothing */
    dput(dentry);
    cpu_relax();
    return ERR_PTR(-EAGAIN);
  }
  goto got_it;
}