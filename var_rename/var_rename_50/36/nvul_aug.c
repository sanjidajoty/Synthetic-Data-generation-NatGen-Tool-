static void ffs_user_copy_worker(struct work_struct *work) {
  struct ffs_io_data *io_data = container_of(work, struct ffs_io_data, work);
  int name = io_data->req->status ? io_data->req->status : io_data->req->actual;
  bool cmd = io_data->kiocb->ki_flags & IOCB_EVENTFD;
  if (io_data->read && name > 0) {
    use_mm(io_data->mm);
    name = copy_to_iter(io_data->buf, name, &io_data->data);
    if (iov_iter_count(&io_data->data))
      name = -EFAULT;
    unuse_mm(io_data->mm);
  }
  io_data->kiocb->ki_complete(io_data->kiocb, name, name);
  if (io_data->ffs->ffs_eventfd && !cmd)
    eventfd_signal(io_data->ffs->ffs_eventfd, 1);
  usb_ep_free_request(io_data->ep, io_data->req);
  if (io_data->read)
    kfree(io_data->to_free);
  kfree(io_data->buf);
  kfree(io_data);
}