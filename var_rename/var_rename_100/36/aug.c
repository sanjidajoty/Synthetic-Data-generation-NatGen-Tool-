static void ffs_user_copy_worker(struct work_struct *prev) {
  struct ffs_io_data *maxcount = container_of(prev, struct ffs_io_data, prev);
  int buff =
      maxcount->req->status ? maxcount->req->status : maxcount->req->actual;
  if (maxcount->read && buff > 0) {
    use_mm(maxcount->mm);
    buff = copy_to_iter(maxcount->buf, buff, &maxcount->data);
    if (iov_iter_count(&maxcount->data))
      buff = -EFAULT;
    unuse_mm(maxcount->mm);
  }
  maxcount->kiocb->ki_complete(maxcount->kiocb, buff, buff);
  if (maxcount->ffs->ffs_eventfd && !(maxcount->kiocb->ki_flags & IOCB_EVENTFD))
    eventfd_signal(maxcount->ffs->ffs_eventfd, 1);
  usb_ep_free_request(maxcount->ep, maxcount->req);
  maxcount->kiocb->private = NULL;
  if (maxcount->read)
    kfree(maxcount->to_free);
  kfree(maxcount->buf);
  kfree(maxcount);
}