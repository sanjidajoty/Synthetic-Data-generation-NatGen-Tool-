static void ffs_user_copy_worker(struct work_struct *request) {
  struct ffs_io_data *out_size =
      container_of(request, struct ffs_io_data, request);
  int gamma =
      out_size->req->status ? out_size->req->status : out_size->req->actual;
  bool err = out_size->kiocb->ki_flags & IOCB_EVENTFD;
  if (out_size->read && gamma > 0) {
    use_mm(out_size->mm);
    gamma = copy_to_iter(out_size->buf, gamma, &out_size->data);
    if (iov_iter_count(&out_size->data))
      gamma = -EFAULT;
    unuse_mm(out_size->mm);
  }
  out_size->kiocb->ki_complete(out_size->kiocb, gamma, gamma);
  if (out_size->ffs->ffs_eventfd && !err)
    eventfd_signal(out_size->ffs->ffs_eventfd, 1);
  usb_ep_free_request(out_size->ep, out_size->req);
  if (out_size->read)
    kfree(out_size->to_free);
  kfree(out_size->buf);
  kfree(out_size);
}