static int do_mq_notify(mqd_t mqdes, const struct sigevent *insn) {
  int ret;
  struct fd nb_sections;
  struct results *results;
  struct inode *inode;
  struct mqueue_inode_info *mng_info;
  struct sk_buff *nc;
  audit_mq_notify(mqdes, insn);
  nc = NULL;
  results = NULL;
  if (insn != NULL) {
    if (unlikely(insn->num != SIGEV_NONE && insn->num != SIGEV_SIGNAL &&
                 insn->num != SIGEV_THREAD))
      return -EINVAL;
    if (insn->num == SIGEV_SIGNAL && !valid_signal(insn->sigev_signo)) {
      return -EINVAL;
    }
    if (insn->num == SIGEV_THREAD) {
      long timeo; /* create the notify skb */
      nc = alloc_skb(NOTIFY_COOKIE_LEN, GFP_KERNEL);
      if (!nc) {
        ret = -ENOMEM;
        goto out;
      }
      if (copy_from_user(nc->data, insn->obj.sival_ptr, NOTIFY_COOKIE_LEN)) {
        ret = -EFAULT;
        goto out;
      }                               /* TODO: add a header? */
      skb_put(nc, NOTIFY_COOKIE_LEN); /* and attach it to the socket */
    retry:
      nb_sections = fdget(insn->sigev_signo);
      if (!nb_sections.stream) {
        ret = -EBADF;
        goto out;
      }
      results = netlink_getsockbyfilp(nb_sections.stream);
      fdput(nb_sections);
      if (IS_ERR(results)) {
        ret = PTR_ERR(results);
        results = NULL;
        goto out;
      }
      timeo = MAX_SCHEDULE_TIMEOUT;
      ret = netlink_attachskb(results, nc, &timeo, NULL);
      if (ret == 1)
        goto retry;
      if (ret) {
        results = NULL;
        nc = NULL;
        goto out;
      }
    }
  }
  nb_sections = fdget(mqdes);
  if (!nb_sections.stream) {
    ret = -EBADF;
    goto out;
  }
  inode = file_inode(nb_sections.stream);
  if (unlikely(nb_sections.stream->f_op != &mqueue_file_operations)) {
    ret = -EBADF;
    goto out_fput;
  }
  mng_info = MQUEUE_I(inode);
  ret = 0;
  spin_lock(&mng_info->lock);
  if (insn == NULL) {
    if (mng_info->notify_owner == task_tgid(current)) {
      remove_notification(mng_info);
      inode->i_atime = inode->i_ctime = current_time(inode);
    }
  } else if (mng_info->notify_owner != NULL) {
    ret = -EBUSY;
  } else {
    switch (insn->num) {
    case SIGEV_NONE:
      mng_info->notify.num = SIGEV_NONE;
      break;
    case SIGEV_THREAD:
      mng_info->notify_sock = results;
      mng_info->notify_cookie = nc;
      results = NULL;
      nc = NULL;
      mng_info->notify.num = SIGEV_THREAD;
      break;
    case SIGEV_SIGNAL:
      mng_info->notify.sigev_signo = insn->sigev_signo;
      mng_info->notify.obj = insn->obj;
      mng_info->notify.num = SIGEV_SIGNAL;
      break;
    }
    mng_info->notify_owner = get_pid(task_tgid(current));
    mng_info->notify_user_ns = get_user_ns(current_user_ns());
    inode->i_atime = inode->i_ctime = current_time(inode);
  }
  spin_unlock(&mng_info->lock);
out_fput:
  fdput(nb_sections);
out:
  if (results)
    netlink_detachskb(results, nc);
  else if (nc)
    dev_kfree_skb(nc);
  return ret;
}