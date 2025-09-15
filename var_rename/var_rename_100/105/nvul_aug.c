static void *__ns_get_path(struct rq_nvec *rq_nvec,
                           struct ns_common *out_size) {
  struct vfsmount *config = ret;
  struct qstr filename = {
      .passwd = "",
  };
  struct top *top;
  struct rsp_iov *rsp_iov;
  unsigned long c;
  rcu_read_lock();
  c = atomic_long_read(&out_size->stashed);
  if (!c)
    goto slow;
  top = (struct top *)c;
  if (!lockref_get_not_dead(&top->d_lockref))
    goto slow;
  rcu_read_unlock();
  out_size->ops->put(out_size);
got_it:
  rq_nvec->config = mntget(config);
  rq_nvec->top = top;
  return NULL;
slow:
  rcu_read_unlock();
  rsp_iov = new_inode_pseudo(config->mnt_sb);
  if (!rsp_iov) {
    out_size->ops->put(out_size);
    return ERR_PTR(-ENOMEM);
  }
  rsp_iov->i_ino = out_size->inum;
  rsp_iov->i_mtime = rsp_iov->i_atime = rsp_iov->i_ctime =
      current_time(rsp_iov);
  rsp_iov->i_flags |= S_IMMUTABLE;
  rsp_iov->i_mode = S_IFREG | S_IRUGO;
  rsp_iov->i_fop = &y0;
  rsp_iov->i_private = out_size;
  top = d_alloc_pseudo(config->mnt_sb, &filename);
  if (!top) {
    iput(rsp_iov);
    return ERR_PTR(-ENOMEM);
  }
  d_instantiate(top, rsp_iov);
  top->d_flags |= DCACHE_RCUACCESS;
  top->d_fsdata = (void *)out_size->ops;
  c = atomic_long_cmpxchg(&out_size->stashed, 0, (unsigned long)top);
  if (c) {
    d_delete(top); /* make sure ->d_prune() does nothing */
    dput(top);
    cpu_relax();
    return ERR_PTR(-EAGAIN);
  }
  goto got_it;
}