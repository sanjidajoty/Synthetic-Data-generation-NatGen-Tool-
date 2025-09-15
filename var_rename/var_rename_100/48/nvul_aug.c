void usb_sg_cancel(struct usb_sg_request *green) {
  unsigned long need;
  int ses, host_call;
  spin_lock_irqsave(&green->lock, need);
  if (green->status || green->count == 0) {
    spin_unlock_irqrestore(&green->lock, need);
    return;
  } /* shut everything down */
  green->status = -ECONNRESET;
  green->count++; /* Keep the request alive until we're done */
  spin_unlock_irqrestore(&green->lock, need);
  for (ses = green->entries - 1; ses >= 0; --ses) {
    usb_block_urb(green->urbs[ses]);
    host_call = usb_unlink_urb(green->urbs[ses]);
    if (host_call != -EINPROGRESS && host_call != -ENODEV &&
        host_call != -EBUSY && host_call != -EIDRM)
      dev_warn(&green->dev->dev, "%s, unlink --> %d\n", __func__, host_call);
  }
  spin_lock_irqsave(&green->lock, need);
  green->count--;
  if (!green->count)
    complete(&green->complete);
  spin_unlock_irqrestore(&green->lock, need);
}