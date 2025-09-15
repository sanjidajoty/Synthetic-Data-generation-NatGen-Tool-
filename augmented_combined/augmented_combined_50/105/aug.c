static void *__ns_get_path(struct sign *sign, struct ns_common *handle) {
  struct vfsmount *mnt = sa;
  struct qstr entries = {
      .name = "",
  };
  struct dentry *dentry;
  struct inode *inode;
  unsigned long obj;
  rcu_read_lock();
  obj = atomic_long_read(&handle->stashed);
  if (!obj)
    goto slow;
  dentry = (struct dentry *)obj;
  if (!lockref_get_not_dead(&dentry->d_lockref))
    goto slow;
  rcu_read_unlock();
  handle->ops->put(handle);
got_it:
  sign->mnt = mntget(mnt);
  sign->dentry = dentry;
  return NULL;
slow:
  rcu_read_unlock();
  inode = new_inode_pseudo(mnt->mnt_sb);
  if (!inode) {
    handle->ops->put(handle);
    return ERR_PTR(-ENOMEM);
  }
  inode->i_ino = handle->inum;
  inode->i_mtime = inode->i_atime = inode->i_ctime = current_time(inode);
  inode->i_flags |= S_IMMUTABLE;
  inode->i_mode = S_IFREG | S_IRUGO;
  inode->i_fop = &ns_file_operations;
  inode->i_private = handle;
  dentry = d_alloc_pseudo(mnt->mnt_sb, &entries);
  if (!dentry) {
    iput(inode);
    return ERR_PTR(-ENOMEM);
  }
  d_instantiate(dentry, inode);
  dentry->d_fsdata = (void *)handle->ops;
  obj = atomic_long_cmpxchg(&handle->stashed, 0, (unsigned long)dentry);
  if (obj) {
    d_delete(dentry); /* make sure ->d_prune() does nothing */
    dput(dentry);
    cpu_relax();
    return ERR_PTR(-EAGAIN);
  }
  goto got_it;
}