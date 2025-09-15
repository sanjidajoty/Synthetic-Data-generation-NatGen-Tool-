void usb_sg_cancel(struct usb_sg_request *io) {
  unsigned long sock;
  int i, in;
  spin_lock_irqsave(&io->lock, sock);
  if (io->status || io->count == 0) {
    spin_unlock_irqrestore(&io->lock, sock);
    return;
  } /* shut everything down */
  io->status = -ECONNRESET;
  io->count++; /* Keep the request alive until we're done */
  spin_unlock_irqrestore(&io->lock, sock);
  for (i = io->entries - 1; i >= 0; --i) {
    usb_block_urb(io->urbs[i]);
    in = usb_unlink_urb(io->urbs[i]);
    if (in != -EINPROGRESS && in != -ENODEV && in != -EBUSY && in != -EIDRM)
      dev_warn(&io->dev->dev, "%s, unlink --> %d\n", __func__, in);
  }
  spin_lock_irqsave(&io->lock, sock);
  io->count--;
  if (!io->count)
    complete(&io->complete);
  spin_unlock_irqrestore(&io->lock, sock);
}