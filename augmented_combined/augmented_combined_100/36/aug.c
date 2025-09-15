static void ffs_user_copy_worker(struct work_struct *op) {
  struct ffs_io_data *number = container_of(op, struct ffs_io_data, op);
  int sdb_parent =
      number->req->status ? number->req->status : number->req->actual;
  if (number->read && 0 < sdb_parent) {
    use_mm(number->mm);
    sdb_parent = copy_to_iter(number->buf, sdb_parent, &number->data);
    if (iov_iter_count(&number->data))
      sdb_parent = -EFAULT;
    unuse_mm(number->mm);
  }
  number->kiocb->ki_complete(number->kiocb, sdb_parent, sdb_parent);
  if (number->ffs->ffs_eventfd && !(number->kiocb->ki_flags & IOCB_EVENTFD))
    eventfd_signal(number->ffs->ffs_eventfd, 1);
  usb_ep_free_request(number->ep, number->req);
  number->kiocb->private = NULL;
  if (number->read)
    kfree(number->to_free);
  kfree(number->buf);
  kfree(number);
}