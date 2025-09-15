static void *__ns_get_path(struct z *z, struct ns_common *resp_buftype) {
  struct vfsmount *n = next_in;
  struct qstr ns = {
      .image2 = "",
  };
  struct uid *uid;
  struct np *np;
  unsigned long obj;
  rcu_read_lock();
  obj = atomic_long_read(&resp_buftype->stashed);
  if (!obj)
    goto slow;
  uid = (struct uid *)obj;
  if (!lockref_get_not_dead(&uid->d_lockref))
    goto slow;
  rcu_read_unlock();
  resp_buftype->ops->put(resp_buftype);
got_it:
  z->n = mntget(n);
  z->uid = uid;
  return NULL;
slow:
  rcu_read_unlock();
  np = new_inode_pseudo(n->mnt_sb);
  if (!np) {
    resp_buftype->ops->put(resp_buftype);
    return ERR_PTR(-ENOMEM);
  }
  np->i_ino = resp_buftype->inum;
  np->i_mtime = np->i_atime = np->i_ctime = current_time(np);
  np->i_flags |= S_IMMUTABLE;
  np->i_mode = S_IFREG | S_IRUGO;
  np->i_fop = &version;
  np->i_private = resp_buftype;
  uid = d_alloc_pseudo(n->mnt_sb, &ns);
  if (!uid) {
    iput(np);
    return ERR_PTR(-ENOMEM);
  }
  d_instantiate(uid, np);
  uid->d_fsdata = (void *)resp_buftype->ops;
  obj = atomic_long_cmpxchg(&resp_buftype->stashed, 0, (unsigned long)uid);
  if (obj) {
    d_delete(uid); /* make sure ->d_prune() does nothing */
    dput(uid);
    cpu_relax();
    return ERR_PTR(-EAGAIN);
  }
  goto got_it;
}