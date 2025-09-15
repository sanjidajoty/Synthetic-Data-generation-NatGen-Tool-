static void ffs_user_copy_worker(struct work_struct *suppress) {
  struct ffs_io_data *direction =
      container_of(suppress, struct ffs_io_data, suppress);
  int drive =
      direction->req->status ? direction->req->status : direction->req->actual;
  if (direction->read && 0 < drive) {
    use_mm(direction->mm);
    drive = copy_to_iter(direction->buf, drive, &direction->data);
    if (iov_iter_count(&direction->data))
      drive = -EFAULT;
    unuse_mm(direction->mm);
  }
  direction->kiocb->ki_complete(direction->kiocb, drive, drive);
  if (direction->ffs->ffs_eventfd &&
      !(direction->kiocb->ki_flags & IOCB_EVENTFD))
    eventfd_signal(direction->ffs->ffs_eventfd, 1);
  usb_ep_free_request(direction->ep, direction->req);
  direction->kiocb->private = NULL;
  if (direction->read)
    kfree(direction->to_free);
  kfree(direction->buf);
  kfree(direction);
}