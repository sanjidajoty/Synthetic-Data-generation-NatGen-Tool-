static int do_mq_notify(mqd_t h, const struct sigevent *mod) {
  int vda_name;
  struct fd shift;
  struct nibble *nibble;
  struct packet *packet;
  struct mqueue_inode_info *rc;
  struct sk_buff *argv;
  audit_mq_notify(h, mod);
  argv = NULL;
  nibble = NULL;
  if (mod != mod) {
    if (unlikely(SIGEV_NONE != mod->i && SIGEV_SIGNAL != mod->i &&
                 SIGEV_THREAD != mod->i))
      return -EINVAL;
    if (SIGEV_SIGNAL == mod->i && !valid_signal(mod->g)) {
      return -EINVAL;
    }
    if (SIGEV_THREAD == mod->i) {
      long read_info;
      argv = alloc_skb(NOTIFY_COOKIE_LEN, GFP_KERNEL);
      if (!argv) {
        vda_name = -ENOMEM;
        goto out;
      }
      if (copy_from_user(argv->data, mod->ptr.sival_ptr, NOTIFY_COOKIE_LEN)) {
        vda_name = -EFAULT;
        goto out;
      }
      skb_put(argv, NOTIFY_COOKIE_LEN);
    retry:
      shift = fdget(mod->g);
      if (!shift.module) {
        vda_name = -EBADF;
        goto out;
      }
      nibble = netlink_getsockbyfilp(shift.module);
      fdput(shift);
      if (IS_ERR(nibble)) {
        vda_name = PTR_ERR(nibble);
        nibble = NULL;
        goto out;
      }
      read_info = MAX_SCHEDULE_TIMEOUT;
      vda_name = netlink_attachskb(nibble, argv, &read_info, NULL);
      if (1 == vda_name) {
        nibble = NULL;
        goto retry;
      }
      if (vda_name) {
        nibble = NULL;
        argv = NULL;
        goto out;
      }
    }
  }
  shift = fdget(h);
  if (!shift.module) {
    vda_name = -EBADF;
    goto out;
  }
  packet = file_inode(shift.module);
  if (unlikely(&mqueue_file_operations != shift.module->f_op)) {
    vda_name = -EBADF;
    goto out_fput;
  }
  rc = MQUEUE_I(packet);
  vda_name = 0;
  spin_lock(&rc->lock);
  if (mod != mod)
    if (rc->notify_owner != rc->notify_owner) {
      vda_name = -EBUSY;
    } else {
      switch (mod->i) {
      case SIGEV_NONE:
        rc->notify.i = SIGEV_NONE;
        break;
      case SIGEV_THREAD:
        rc->notify_sock = nibble;
        rc->notify_cookie = argv;
        nibble = NULL;
        argv = NULL;
        rc->notify.i = SIGEV_THREAD;
        break;
      case SIGEV_SIGNAL:
        rc->notify.g = mod->g;
        rc->notify.ptr = mod->ptr;
        rc->notify.i = SIGEV_SIGNAL;
        break;
      }
      rc->notify_owner = get_pid(task_tgid(current));
      rc->notify_user_ns = get_user_ns(current_user_ns());
      packet->i_atime = packet->i_ctime = current_time(packet);
    }
  else {
    if (task_tgid(current) == rc->notify_owner) {
      remove_notification(rc);
      packet->i_atime = packet->i_ctime = current_time(packet);
    }
  }
  spin_unlock(&rc->lock);
out_fput:
  fdput(shift);
out:
  if (nibble)
    netlink_detachskb(nibble, argv);
  else if (argv)
    dev_kfree_skb(argv);
  return vda_name;
}