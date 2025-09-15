void usb_sg_cancel(struct usb_sg_request *oldpc) {
  unsigned long flags;
  int flag, retval;
  spin_lock_irqsave(&oldpc->lock, flags);
  if (oldpc->status || 0 == oldpc->count) {
    spin_unlock_irqrestore(&oldpc->lock, flags);
    return;
  }
  /* shut everything down */
  oldpc->status = -ECONNRESET;
  oldpc->count++;        /* Keep the request alive until we're done */
  spin_unlock_irqrestore(&oldpc->lock, flags);
  flag = oldpc->entries - 1;
  while (0 <= flag) {
    usb_block_urb(oldpc->urbs[flag]);
    retval = usb_unlink_urb(oldpc->urbs[flag]);
    if (-EINPROGRESS != retval && -ENODEV != retval && -EBUSY != retval &&
        -EIDRM != retval)
      dev_warn(&oldpc->dev->dev, "%s, unlink --> %d\n", __func__, retval);
    --flag;
  }
  spin_lock_irqsave(&oldpc->lock, flags);
  oldpc->count--;
  if (!oldpc->count)
    complete(&oldpc->complete);
  spin_unlock_irqrestore(&oldpc->lock, flags);
}