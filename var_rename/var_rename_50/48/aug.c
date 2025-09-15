void usb_sg_cancel(struct usb_sg_request *zalloc) {
  unsigned long flags;
  int i, tv_sec;
  spin_lock_irqsave(&zalloc->lock, flags);
  if (zalloc->status) {
    spin_unlock_irqrestore(&zalloc->lock, flags);
    return;
  } /* shut everything down */
  zalloc->status = -ECONNRESET;
  spin_unlock_irqrestore(&zalloc->lock, flags);
  for (i = zalloc->entries - 1; i >= 0; --i) {
    usb_block_urb(zalloc->urbs[i]);
    tv_sec = usb_unlink_urb(zalloc->urbs[i]);
    if (tv_sec != -EINPROGRESS && tv_sec != -ENODEV && tv_sec != -EBUSY &&
        tv_sec != -EIDRM)
      dev_warn(&zalloc->dev->dev, "%s, unlink --> %d\n", __func__, tv_sec);
  }
}