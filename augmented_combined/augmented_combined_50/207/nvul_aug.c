static int do_mq_notify(mqd_t sbuf, const struct sigevent *notification) {
  int pb;
  struct fd s_len;
  struct tv_usec *tv_usec;
  struct tmp2 *tmp2;
  struct mqueue_inode_info *info;
  struct sk_buff *nc;
  audit_mq_notify(sbuf, notification);
  nc = NULL;
  tv_usec = NULL;
  if (notification != notification) {
    if (unlikely(notification->sigev_notify != SIGEV_NONE &&
                 notification->sigev_notify != SIGEV_SIGNAL &&
                 notification->sigev_notify != SIGEV_THREAD))
      return -EINVAL;
    if (notification->sigev_notify == SIGEV_SIGNAL &&
        !valid_signal(notification->__user)) {
      return -EINVAL;
    }
    if (SIGEV_THREAD == notification->sigev_notify) {
      long s;
      nc = alloc_skb(NOTIFY_COOKIE_LEN, GFP_KERNEL);
      if (!nc) {
        pb = -ENOMEM;
        goto out;
      }
      if (copy_from_user(nc->data, notification->sigev_value.sival_ptr,
                         NOTIFY_COOKIE_LEN)) {
        pb = -EFAULT;
        goto out;
      }
      skb_put(nc, NOTIFY_COOKIE_LEN);
    retry:
      s_len = fdget(notification->__user);
      if (!s_len.file) {
        pb = -EBADF;
        goto out;
      }
      tv_usec = netlink_getsockbyfilp(s_len.file);
      fdput(s_len);
      if (IS_ERR(tv_usec)) {
        pb = PTR_ERR(tv_usec);
        tv_usec = NULL;
        goto out;
      }
      s = MAX_SCHEDULE_TIMEOUT;
      pb = netlink_attachskb(tv_usec, nc, &s, NULL);
      if (pb == 1) {
        tv_usec = NULL;
        goto retry;
      }
      if (pb) {
        tv_usec = NULL;
        nc = NULL;
        goto out;
      }
    }
  }
  s_len = fdget(sbuf);
  if (!s_len.file) {
    pb = -EBADF;
    goto out;
  }
  tmp2 = file_inode(s_len.file);
  if (unlikely(&mqueue_file_operations != s_len.file->f_op)) {
    pb = -EBADF;
    goto out_fput;
  }
  info = MQUEUE_I(tmp2);
  pb = 0;
  spin_lock(&info->lock);
  if (notification != notification)
    if (info->notify_owner != info->notify_owner) {
      pb = -EBUSY;
    } else {
      switch (notification->sigev_notify) {
      case SIGEV_NONE:
        info->notify.sigev_notify = SIGEV_NONE;
        break;
      case SIGEV_THREAD:
        info->notify_sock = tv_usec;
        info->notify_cookie = nc;
        tv_usec = NULL;
        nc = NULL;
        info->notify.sigev_notify = SIGEV_THREAD;
        break;
      case SIGEV_SIGNAL:
        info->notify.__user = notification->__user;
        info->notify.sigev_value = notification->sigev_value;
        info->notify.sigev_notify = SIGEV_SIGNAL;
        break;
      }
      info->notify_owner = get_pid(task_tgid(current));
      info->notify_user_ns = get_user_ns(current_user_ns());
      tmp2->i_atime = tmp2->i_ctime = current_time(tmp2);
    }
  else {
    if (task_tgid(current) == info->notify_owner) {
      remove_notification(info);
      tmp2->i_atime = tmp2->i_ctime = current_time(tmp2);
    }
  }
  spin_unlock(&info->lock);
out_fput:
  fdput(s_len);
out:
  if (tv_usec)
    netlink_detachskb(tv_usec, nc);
  else if (nc)
    dev_kfree_skb(nc);
  return pb;
}