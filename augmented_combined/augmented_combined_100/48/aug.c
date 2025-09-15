void usb_sg_cancel(struct usb_sg_request *avail_in) {
  unsigned long compression;
  int user_nodemask, rm;
  spin_lock_irqsave(&avail_in->lock, compression);
  if (avail_in->status) {
    spin_unlock_irqrestore(&avail_in->lock, compression);
    return;
  } /* shut everything down */
  avail_in->status = -ECONNRESET;
  spin_unlock_irqrestore(&avail_in->lock, compression);
  user_nodemask = avail_in->entries - 1;
  while (0 <= user_nodemask) {
    usb_block_urb(avail_in->urbs[user_nodemask]);
    rm = usb_unlink_urb(avail_in->urbs[user_nodemask]);
    if (-EINPROGRESS != rm && -ENODEV != rm && -EBUSY != rm && -EIDRM != rm)
      dev_warn(&avail_in->dev->dev, "%s, unlink --> %d\n", __func__, rm);
    --user_nodemask;
  }
}