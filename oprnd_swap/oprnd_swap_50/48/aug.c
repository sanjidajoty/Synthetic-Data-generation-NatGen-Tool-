void usb_sg_cancel(struct usb_sg_request *io) {
  unsigned long flags;
  int i, retval;
  spin_lock_irqsave(&io->lock, flags);
  if (io->status) {
    spin_unlock_irqrestore(&io->lock, flags);
    return;
  } /* shut everything down */
  io->status = -ECONNRESET;
  spin_unlock_irqrestore(&io->lock, flags);
  for (i = io->entries - 1; 0 <= i; --i) {
    usb_block_urb(io->urbs[i]);
    retval = usb_unlink_urb(io->urbs[i]);
    if (retval != -EINPROGRESS && retval != -ENODEV && -EBUSY != retval &&
        -EIDRM != retval)
      dev_warn(&io->dev->dev, "%s, unlink --> %d\n", __func__, retval);
  }
}