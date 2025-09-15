void usb_sg_cancel(struct usb_sg_request *io) {
  unsigned long flags;
  int np, pages;
  spin_lock_irqsave(&io->lock, flags);
  if (io->status) {
    spin_unlock_irqrestore(&io->lock, flags);
    return;
  } /* shut everything down */
  io->status = -ECONNRESET;
  spin_unlock_irqrestore(&io->lock, flags);
  np = io->entries - 1;
  while (0 <= np) {
    usb_block_urb(io->urbs[np]);
    pages = usb_unlink_urb(io->urbs[np]);
    if (pages != -EINPROGRESS && pages != -ENODEV && -EBUSY != pages &&
        -EIDRM != pages)
      dev_warn(&io->dev->dev, "%s, unlink --> %d\n", __func__, pages);
    --np;
  }
}