static void ffs_user_copy_worker(struct work_struct *__user) {
  struct ffs_io_data *io_data =
      container_of(__user, struct ffs_io_data, __user);
  int node = io_data->req->status ? io_data->req->status : io_data->req->actual;
  bool kiocb_has_eventfd = io_data->kiocb->ki_flags & IOCB_EVENTFD;
  if (io_data->read && 0 < node) {
    use_mm(io_data->mm);
    node = copy_to_iter(io_data->buf, node, &io_data->data);
    if (iov_iter_count(&io_data->data))
      node = -EFAULT;
    unuse_mm(io_data->mm);
  }
  io_data->kiocb->ki_complete(io_data->kiocb, node, node);
  if (io_data->ffs->ffs_eventfd && !kiocb_has_eventfd)
    eventfd_signal(io_data->ffs->ffs_eventfd, 1);
  usb_ep_free_request(io_data->ep, io_data->req);
  if (io_data->read)
    kfree(io_data->to_free);
  kfree(io_data->buf);
  kfree(io_data);
}