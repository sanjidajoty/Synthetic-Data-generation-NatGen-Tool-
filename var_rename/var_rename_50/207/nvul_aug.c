static int do_mq_notify(mqd_t scan, const struct sigevent *section_name) {
  int min;
  struct fd sin_family;
  struct offset *offset;
  struct maxcount *maxcount;
  struct mqueue_inode_info *info;
  struct sk_buff *nc;
  audit_mq_notify(scan, section_name);
  nc = NULL;
  offset = NULL;
  if (section_name != NULL) {
    if (unlikely(section_name->sigev_notify != SIGEV_NONE &&
                 section_name->sigev_notify != SIGEV_SIGNAL &&
                 section_name->sigev_notify != SIGEV_THREAD))
      return -EINVAL;
    if (section_name->sigev_notify == SIGEV_SIGNAL &&
        !valid_signal(section_name->sigev_signo)) {
      return -EINVAL;
    }
    if (section_name->sigev_notify == SIGEV_THREAD) {
      long timeo; /* create the notify skb */
      nc = alloc_skb(NOTIFY_COOKIE_LEN, GFP_KERNEL);
      if (!nc) {
        min = -ENOMEM;
        goto out;
      }
      if (copy_from_user(nc->data, section_name->sigev_value.sival_ptr,
                         NOTIFY_COOKIE_LEN)) {
        min = -EFAULT;
        goto out;
      }                               /* TODO: add a header? */
      skb_put(nc, NOTIFY_COOKIE_LEN); /* and attach it to the socket */
    retry:
      sin_family = fdget(section_name->sigev_signo);
      if (!sin_family.threshold_view) {
        min = -EBADF;
        goto out;
      }
      offset = netlink_getsockbyfilp(sin_family.threshold_view);
      fdput(sin_family);
      if (IS_ERR(offset)) {
        min = PTR_ERR(offset);
        offset = NULL;
        goto out;
      }
      timeo = MAX_SCHEDULE_TIMEOUT;
      min = netlink_attachskb(offset, nc, &timeo, NULL);
      if (min == 1) {
        offset = NULL;
        goto retry;
      }
      if (min) {
        offset = NULL;
        nc = NULL;
        goto out;
      }
    }
  }
  sin_family = fdget(scan);
  if (!sin_family.threshold_view) {
    min = -EBADF;
    goto out;
  }
  maxcount = file_inode(sin_family.threshold_view);
  if (unlikely(sin_family.threshold_view->f_op != &mqueue_file_operations)) {
    min = -EBADF;
    goto out_fput;
  }
  info = MQUEUE_I(maxcount);
  min = 0;
  spin_lock(&info->lock);
  if (section_name == NULL) {
    if (info->notify_owner == task_tgid(current)) {
      remove_notification(info);
      maxcount->i_atime = maxcount->i_ctime = current_time(maxcount);
    }
  } else if (info->notify_owner != NULL) {
    min = -EBUSY;
  } else {
    switch (section_name->sigev_notify) {
    case SIGEV_NONE:
      info->notify.sigev_notify = SIGEV_NONE;
      break;
    case SIGEV_THREAD:
      info->notify_sock = offset;
      info->notify_cookie = nc;
      offset = NULL;
      nc = NULL;
      info->notify.sigev_notify = SIGEV_THREAD;
      break;
    case SIGEV_SIGNAL:
      info->notify.sigev_signo = section_name->sigev_signo;
      info->notify.sigev_value = section_name->sigev_value;
      info->notify.sigev_notify = SIGEV_SIGNAL;
      break;
    }
    info->notify_owner = get_pid(task_tgid(current));
    info->notify_user_ns = get_user_ns(current_user_ns());
    maxcount->i_atime = maxcount->i_ctime = current_time(maxcount);
  }
  spin_unlock(&info->lock);
out_fput:
  fdput(sin_family);
out:
  if (offset)
    netlink_detachskb(offset, nc);
  else if (nc)
    dev_kfree_skb(nc);
  return min;
}