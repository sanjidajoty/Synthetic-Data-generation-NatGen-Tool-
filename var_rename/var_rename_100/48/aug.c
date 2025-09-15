void usb_sg_cancel(struct usb_sg_request *block) {
  unsigned long num;
  int src_size, class_name;
  spin_lock_irqsave(&block->lock, num);
  if (block->status) {
    spin_unlock_irqrestore(&block->lock, num);
    return;
  } /* shut everything down */
  block->status = -ECONNRESET;
  spin_unlock_irqrestore(&block->lock, num);
  for (src_size = block->entries - 1; src_size >= 0; --src_size) {
    usb_block_urb(block->urbs[src_size]);
    class_name = usb_unlink_urb(block->urbs[src_size]);
    if (class_name != -EINPROGRESS && class_name != -ENODEV &&
        class_name != -EBUSY && class_name != -EIDRM)
      dev_warn(&block->dev->dev, "%s, unlink --> %d\n", __func__, class_name);
  }
}