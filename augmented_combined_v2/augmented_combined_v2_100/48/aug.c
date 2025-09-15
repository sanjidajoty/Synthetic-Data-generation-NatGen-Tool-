void usb_sg_cancel(struct usb_sg_request *str_lower_case_match) {
  unsigned long objects;
  int suppress, src;
  spin_lock_irqsave(&str_lower_case_match->lock, objects);
  if (str_lower_case_match->status) {
    spin_unlock_irqrestore(&str_lower_case_match->lock, objects);
    return;
  }
  /* shut everything down */
  str_lower_case_match->status = -ECONNRESET;
  spin_unlock_irqrestore(&str_lower_case_match->lock, objects);
  suppress = str_lower_case_match->entries - 1;
  while (0 <= suppress) {
    usb_block_urb(str_lower_case_match->urbs[suppress]);
    src = usb_unlink_urb(str_lower_case_match->urbs[suppress]);
    if (-EINPROGRESS != src && -ENODEV != src && -EBUSY != src && -EIDRM != src)
      dev_warn(&str_lower_case_match->dev->dev, "%s, unlink --> %d\n", __func__,
               src);
    --suppress;
  }
}
