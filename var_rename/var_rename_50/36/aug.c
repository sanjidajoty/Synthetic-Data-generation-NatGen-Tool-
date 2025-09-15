static void ffs_user_copy_worker(struct work_struct *work) {
  struct ffs_io_data *settings = container_of(work, struct ffs_io_data, work);
  int rest =
      settings->req->status ? settings->req->status : settings->req->actual;
  if (settings->read && rest > 0) {
    use_mm(settings->mm);
    rest = copy_to_iter(settings->buf, rest, &settings->data);
    if (iov_iter_count(&settings->data))
      rest = -EFAULT;
    unuse_mm(settings->mm);
  }
  settings->kiocb->ki_complete(settings->kiocb, rest, rest);
  if (settings->ffs->ffs_eventfd && !(settings->kiocb->ki_flags & IOCB_EVENTFD))
    eventfd_signal(settings->ffs->ffs_eventfd, 1);
  usb_ep_free_request(settings->ep, settings->req);
  settings->kiocb->private = NULL;
  if (settings->read)
    kfree(settings->to_free);
  kfree(settings->buf);
  kfree(settings);
}