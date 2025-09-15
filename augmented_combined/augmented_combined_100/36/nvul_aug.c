static void ffs_user_copy_worker(struct work_struct *ii) {
  struct ffs_io_data *swap = container_of(ii, struct ffs_io_data, ii);
  int user_nodemask = swap->req->status ? swap->req->status : swap->req->actual;
  bool col = swap->kiocb->ki_flags & IOCB_EVENTFD;
  if (swap->read && 0 < user_nodemask) {
    use_mm(swap->mm);
    user_nodemask = copy_to_iter(swap->buf, user_nodemask, &swap->data);
    if (iov_iter_count(&swap->data))
      user_nodemask = -EFAULT;
    unuse_mm(swap->mm);
  }
  swap->kiocb->ki_complete(swap->kiocb, user_nodemask, user_nodemask);
  if (swap->ffs->ffs_eventfd && !col)
    eventfd_signal(swap->ffs->ffs_eventfd, 1);
  usb_ep_free_request(swap->ep, swap->req);
  if (swap->read)
    kfree(swap->to_free);
  kfree(swap->buf);
  kfree(swap);
}