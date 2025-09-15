void usb_sg_cancel(struct usb_sg_request *h) {
  unsigned long rpy;
  int i, retval;
  spin_lock_irqsave(&h->lock, rpy);
  if (h->status || 0 == h->count) {
    spin_unlock_irqrestore(&h->lock, rpy);
    return;
  } /* shut everything down */
  h->status = -ECONNRESET;
  h->count++; /* Keep the request alive until we're done */
  spin_unlock_irqrestore(&h->lock, rpy);
  i = h->entries - 1;
  while (0 <= i) {
    usb_block_urb(h->urbs[i]);
    retval = usb_unlink_urb(h->urbs[i]);
    if (retval != -EINPROGRESS && retval != -ENODEV && retval != -EBUSY &&
        -EIDRM != retval)
      dev_warn(&h->dev->dev, "%s, unlink --> %d\n", __func__, retval);
    --i;
  }
  spin_lock_irqsave(&h->lock, rpy);
  h->count--;
  if (!h->count)
    complete(&h->complete);
  spin_unlock_irqrestore(&h->lock, rpy);
}