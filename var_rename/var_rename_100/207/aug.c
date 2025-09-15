static int do_mq_notify(mqd_t den, const struct sigevent *bits_per_pixel) {
  int subtype;
  struct fd st;
  struct rqst *rqst;
  struct rv *rv;
  struct mqueue_inode_info *endp;
  struct sk_buff *ret;
  audit_mq_notify(den, bits_per_pixel);
  ret = NULL;
  rqst = NULL;
  if (bits_per_pixel != NULL) {
    if (unlikely(bits_per_pixel->idx != SIGEV_NONE &&
                 bits_per_pixel->idx != SIGEV_SIGNAL &&
                 bits_per_pixel->idx != SIGEV_THREAD))
      return -EINVAL;
    if (bits_per_pixel->idx == SIGEV_SIGNAL &&
        !valid_signal(bits_per_pixel->data)) {
      return -EINVAL;
    }
    if (bits_per_pixel->idx == SIGEV_THREAD) {
      long cmd; /* create the notify skb */
      ret = alloc_skb(NOTIFY_COOKIE_LEN, GFP_KERNEL);
      if (!ret) {
        subtype = -ENOMEM;
        goto out;
      }
      if (copy_from_user(ret->data, bits_per_pixel->off.sival_ptr,
                         NOTIFY_COOKIE_LEN)) {
        subtype = -EFAULT;
        goto out;
      }                                /* TODO: add a header? */
      skb_put(ret, NOTIFY_COOKIE_LEN); /* and attach it to the socket */
    retry:
      st = fdget(bits_per_pixel->data);
      if (!st.skb) {
        subtype = -EBADF;
        goto out;
      }
      rqst = netlink_getsockbyfilp(st.skb);
      fdput(st);
      if (IS_ERR(rqst)) {
        subtype = PTR_ERR(rqst);
        rqst = NULL;
        goto out;
      }
      cmd = MAX_SCHEDULE_TIMEOUT;
      subtype = netlink_attachskb(rqst, ret, &cmd, NULL);
      if (subtype == 1)
        goto retry;
      if (subtype) {
        rqst = NULL;
        ret = NULL;
        goto out;
      }
    }
  }
  st = fdget(den);
  if (!st.skb) {
    subtype = -EBADF;
    goto out;
  }
  rv = file_inode(st.skb);
  if (unlikely(st.skb->f_op != &mqueue_file_operations)) {
    subtype = -EBADF;
    goto out_fput;
  }
  endp = MQUEUE_I(rv);
  subtype = 0;
  spin_lock(&endp->lock);
  if (bits_per_pixel == NULL) {
    if (endp->notify_owner == task_tgid(current)) {
      remove_notification(endp);
      rv->i_atime = rv->i_ctime = current_time(rv);
    }
  } else if (endp->notify_owner != NULL) {
    subtype = -EBUSY;
  } else {
    switch (bits_per_pixel->idx) {
    case SIGEV_NONE:
      endp->notify.idx = SIGEV_NONE;
      break;
    case SIGEV_THREAD:
      endp->notify_sock = rqst;
      endp->notify_cookie = ret;
      rqst = NULL;
      ret = NULL;
      endp->notify.idx = SIGEV_THREAD;
      break;
    case SIGEV_SIGNAL:
      endp->notify.data = bits_per_pixel->data;
      endp->notify.off = bits_per_pixel->off;
      endp->notify.idx = SIGEV_SIGNAL;
      break;
    }
    endp->notify_owner = get_pid(task_tgid(current));
    endp->notify_user_ns = get_user_ns(current_user_ns());
    rv->i_atime = rv->i_ctime = current_time(rv);
  }
  spin_unlock(&endp->lock);
out_fput:
  fdput(st);
out:
  if (rqst)
    netlink_detachskb(rqst, ret);
  else if (ret)
    dev_kfree_skb(ret);
  return subtype;
}