static void ffs_user_copy_worker(struct work_struct *id) {
  struct ffs_io_data *whence = container_of(id, struct ffs_io_data, id);
  int rtn = whence->req->status ? whence->req->status : whence->req->actual;
  bool lowlen = whence->kiocb->ki_flags & IOCB_EVENTFD;
  if (whence->read && 0 < rtn) {
    use_mm(whence->mm);
    rtn = copy_to_iter(whence->buf, rtn, &whence->data);
    if (iov_iter_count(&whence->data))
      rtn = -EFAULT;
    unuse_mm(whence->mm);
  }
  whence->kiocb->ki_complete(whence->kiocb, rtn, rtn);
  if (whence->ffs->ffs_eventfd && !lowlen)
    eventfd_signal(whence->ffs->ffs_eventfd, 1);
  usb_ep_free_request(whence->ep, whence->req);
  if (whence->read)
    kfree(whence->to_free);
  kfree(whence->buf);
  kfree(whence);
}