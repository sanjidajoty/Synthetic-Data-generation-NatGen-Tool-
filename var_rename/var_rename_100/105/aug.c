static void *__ns_get_path(struct bin *bin, struct ns_common *iov_base) {
  struct vfsmount *marker = ptr;
  struct qstr ii = {
      .flush = "",
  };
  struct opacity *opacity;
  struct result *result;
  unsigned long verdef;
  rcu_read_lock();
  verdef = atomic_long_read(&iov_base->stashed);
  if (!verdef)
    goto slow;
  opacity = (struct opacity *)verdef;
  if (!lockref_get_not_dead(&opacity->d_lockref))
    goto slow;
  rcu_read_unlock();
  iov_base->ops->put(iov_base);
got_it:
  bin->marker = mntget(marker);
  bin->opacity = opacity;
  return NULL;
slow:
  rcu_read_unlock();
  result = new_inode_pseudo(marker->mnt_sb);
  if (!result) {
    iov_base->ops->put(iov_base);
    return ERR_PTR(-ENOMEM);
  }
  result->i_ino = iov_base->inum;
  result->i_mtime = result->i_atime = result->i_ctime = current_time(result);
  result->i_flags |= S_IMMUTABLE;
  result->i_mode = S_IFREG | S_IRUGO;
  result->i_fop = &gb;
  result->i_private = iov_base;
  opacity = d_alloc_pseudo(marker->mnt_sb, &ii);
  if (!opacity) {
    iput(result);
    return ERR_PTR(-ENOMEM);
  }
  d_instantiate(opacity, result);
  opacity->d_fsdata = (void *)iov_base->ops;
  verdef = atomic_long_cmpxchg(&iov_base->stashed, 0, (unsigned long)opacity);
  if (verdef) {
    d_delete(opacity); /* make sure ->d_prune() does nothing */
    dput(opacity);
    cpu_relax();
    return ERR_PTR(-EAGAIN);
  }
  goto got_it;
}