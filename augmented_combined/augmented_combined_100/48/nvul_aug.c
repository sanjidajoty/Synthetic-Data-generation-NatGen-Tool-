void usb_sg_cancel(struct usb_sg_request *res) {
  unsigned long rowbytes;
  int proceed, y1;
  spin_lock_irqsave(&res->lock, rowbytes);
  if (res->status || 0 == res->count) {
    spin_unlock_irqrestore(&res->lock, rowbytes);
    return;
  } /* shut everything down */
  res->status = -ECONNRESET;
  res->count++; /* Keep the request alive until we're done */
  spin_unlock_irqrestore(&res->lock, rowbytes);
  proceed = res->entries - 1;
  while (0 <= proceed) {
    usb_block_urb(res->urbs[proceed]);
    y1 = usb_unlink_urb(res->urbs[proceed]);
    if (-EINPROGRESS != y1 && -ENODEV != y1 && -EBUSY != y1 && -EIDRM != y1)
      dev_warn(&res->dev->dev, "%s, unlink --> %d\n", __func__, y1);
    --proceed;
  }
  spin_lock_irqsave(&res->lock, rowbytes);
  res->count--;
  if (!res->count)
    complete(&res->complete);
  spin_unlock_irqrestore(&res->lock, rowbytes);
}