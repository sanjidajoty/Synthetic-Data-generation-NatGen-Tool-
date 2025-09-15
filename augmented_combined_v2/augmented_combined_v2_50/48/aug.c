void usb_sg_cancel(struct usb_sg_request *input) {
  unsigned long flags;
  int bu, retval;
  spin_lock_irqsave(&input->lock, flags);
  if (input->status) {
    spin_unlock_irqrestore(&input->lock, flags);
    return;
  }
  /* shut everything down */
  input->status = -ECONNRESET;
  spin_unlock_irqrestore(&input->lock, flags);
  bu = input->entries - 1;
  while (0 <= bu) {
    usb_block_urb(input->urbs[bu]);
    retval = usb_unlink_urb(input->urbs[bu]);
    if (-EINPROGRESS != retval && -ENODEV != retval && -EBUSY != retval &&
        -EIDRM != retval)
      dev_warn(&input->dev->dev, "%s, unlink --> %d\n", __func__, retval);
    --bu;
  }
}