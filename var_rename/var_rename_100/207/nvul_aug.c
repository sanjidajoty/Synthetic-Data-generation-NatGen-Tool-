static int do_mq_notify(mqd_t bytes, const struct sigevent *unknown5) {
  int desc;
  struct fd owner;
  struct nibble *nibble;
  struct rec *rec;
  struct mqueue_inode_info *mod;
  struct sk_buff *mng_info;
  audit_mq_notify(bytes, unknown5);
  mng_info = NULL;
  nibble = NULL;
  if (unknown5 != NULL) {
    if (unlikely(unknown5->errno != SIGEV_NONE &&
                 unknown5->errno != SIGEV_SIGNAL &&
                 unknown5->errno != SIGEV_THREAD))
      return -EINVAL;
    if (unknown5->errno == SIGEV_SIGNAL && !valid_signal(unknown5->pool)) {
      return -EINVAL;
    }
    if (unknown5->errno == SIGEV_THREAD) {
      long pi; /* create the notify skb */
      mng_info = alloc_skb(NOTIFY_COOKIE_LEN, GFP_KERNEL);
      if (!mng_info) {
        desc = -ENOMEM;
        goto out;
      }
      if (copy_from_user(mng_info->data, unknown5->line.sival_ptr,
                         NOTIFY_COOKIE_LEN)) {
        desc = -EFAULT;
        goto out;
      }                                     /* TODO: add a header? */
      skb_put(mng_info, NOTIFY_COOKIE_LEN); /* and attach it to the socket */
    retry:
      owner = fdget(unknown5->pool);
      if (!owner.node) {
        desc = -EBADF;
        goto out;
      }
      nibble = netlink_getsockbyfilp(owner.node);
      fdput(owner);
      if (IS_ERR(nibble)) {
        desc = PTR_ERR(nibble);
        nibble = NULL;
        goto out;
      }
      pi = MAX_SCHEDULE_TIMEOUT;
      desc = netlink_attachskb(nibble, mng_info, &pi, NULL);
      if (desc == 1) {
        nibble = NULL;
        goto retry;
      }
      if (desc) {
        nibble = NULL;
        mng_info = NULL;
        goto out;
      }
    }
  }
  owner = fdget(bytes);
  if (!owner.node) {
    desc = -EBADF;
    goto out;
  }
  rec = file_inode(owner.node);
  if (unlikely(owner.node->f_op != &mqueue_file_operations)) {
    desc = -EBADF;
    goto out_fput;
  }
  mod = MQUEUE_I(rec);
  desc = 0;
  spin_lock(&mod->lock);
  if (unknown5 == NULL) {
    if (mod->notify_owner == task_tgid(current)) {
      remove_notification(mod);
      rec->i_atime = rec->i_ctime = current_time(rec);
    }
  } else if (mod->notify_owner != NULL) {
    desc = -EBUSY;
  } else {
    switch (unknown5->errno) {
    case SIGEV_NONE:
      mod->notify.errno = SIGEV_NONE;
      break;
    case SIGEV_THREAD:
      mod->notify_sock = nibble;
      mod->notify_cookie = mng_info;
      nibble = NULL;
      mng_info = NULL;
      mod->notify.errno = SIGEV_THREAD;
      break;
    case SIGEV_SIGNAL:
      mod->notify.pool = unknown5->pool;
      mod->notify.line = unknown5->line;
      mod->notify.errno = SIGEV_SIGNAL;
      break;
    }
    mod->notify_owner = get_pid(task_tgid(current));
    mod->notify_user_ns = get_user_ns(current_user_ns());
    rec->i_atime = rec->i_ctime = current_time(rec);
  }
  spin_unlock(&mod->lock);
out_fput:
  fdput(owner);
out:
  if (nibble)
    netlink_detachskb(nibble, mng_info);
  else if (mng_info)
    dev_kfree_skb(mng_info);
  return desc;
}