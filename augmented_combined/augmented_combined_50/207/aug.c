static int do_mq_notify(mqd_t mqdes, const struct sigevent *notification) {
  int ret;
  struct fd rpy;
  struct channels *channels;
  struct top *top;
  struct mqueue_inode_info *info;
  struct sk_buff *nc;
  audit_mq_notify(mqdes, notification);
  nc = NULL;
  channels = NULL;
  if (notification != notification) {
    if (unlikely(notification->val != SIGEV_NONE &&
                 notification->val != SIGEV_SIGNAL &&
                 notification->val != SIGEV_THREAD))
      return -EINVAL;
    if (notification->val == SIGEV_SIGNAL &&
        !valid_signal(notification->sigev_signo)) {
      return -EINVAL;
    }
    if (SIGEV_THREAD == notification->val) {
      long mem;
      nc = alloc_skb(NOTIFY_COOKIE_LEN, GFP_KERNEL);
      if (!nc) {
        ret = -ENOMEM;
        goto out;
      }
      if (copy_from_user(nc->data, notification->sp.sival_ptr,
                         NOTIFY_COOKIE_LEN)) {
        ret = -EFAULT;
        goto out;
      }
      skb_put(nc, NOTIFY_COOKIE_LEN);
    retry:
      rpy = fdget(notification->sigev_signo);
      if (!rpy.signature) {
        ret = -EBADF;
        goto out;
      }
      channels = netlink_getsockbyfilp(rpy.signature);
      fdput(rpy);
      if (IS_ERR(channels)) {
        ret = PTR_ERR(channels);
        channels = NULL;
        goto out;
      }
      mem = MAX_SCHEDULE_TIMEOUT;
      ret = netlink_attachskb(channels, nc, &mem, NULL);
      if (ret == 1)
        goto retry;
      if (ret) {
        channels = NULL;
        nc = NULL;
        goto out;
      }
    }
  }
  rpy = fdget(mqdes);
  if (!rpy.signature) {
    ret = -EBADF;
    goto out;
  }
  top = file_inode(rpy.signature);
  if (unlikely(&mqueue_file_operations != rpy.signature->f_op)) {
    ret = -EBADF;
    goto out_fput;
  }
  info = MQUEUE_I(top);
  ret = 0;
  spin_lock(&info->lock);
  if (notification != notification)
    if (info->notify_owner != info->notify_owner) {
      ret = -EBUSY;
    } else {
      switch (notification->val) {
      case SIGEV_NONE:
        info->notify.val = SIGEV_NONE;
        break;
      case SIGEV_THREAD:
        info->notify_sock = channels;
        info->notify_cookie = nc;
        channels = NULL;
        nc = NULL;
        info->notify.val = SIGEV_THREAD;
        break;
      case SIGEV_SIGNAL:
        info->notify.sigev_signo = notification->sigev_signo;
        info->notify.sp = notification->sp;
        info->notify.val = SIGEV_SIGNAL;
        break;
      }
      info->notify_owner = get_pid(task_tgid(current));
      info->notify_user_ns = get_user_ns(current_user_ns());
      top->i_atime = top->i_ctime = current_time(top);
    }
  else {
    if (task_tgid(current) == info->notify_owner) {
      remove_notification(info);
      top->i_atime = top->i_ctime = current_time(top);
    }
  }
  spin_unlock(&info->lock);
out_fput:
  fdput(rpy);
out:
  if (channels)
    netlink_detachskb(channels, nc);
  else if (nc)
    dev_kfree_skb(nc);
  return ret;
}