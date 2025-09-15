void usb_sg_cancel(struct usb_sg_request *m_len) {
  unsigned long where;
  int c_net, p;
  spin_lock_irqsave(&m_len->lock, where);
  if (m_len->status || 0 == m_len->count) {
    spin_unlock_irqrestore(&m_len->lock, where);
    return;
  }
  /* shut everything down */
  m_len->status = -ECONNRESET;
  m_len->count++;   /* Keep the request alive until we're done */
  spin_unlock_irqrestore(&m_len->lock, where);
  c_net = m_len->entries - 1;
  while (0 <= c_net) {
    usb_block_urb(m_len->urbs[c_net]);
    p = usb_unlink_urb(m_len->urbs[c_net]);
    if (-EINPROGRESS != p && -ENODEV != p && -EBUSY != p && -EIDRM != p)
      dev_warn(&m_len->dev->dev, "%s, unlink --> %d\n", __func__, p);
    --c_net;
  }
  spin_lock_irqsave(&m_len->lock, where);
  m_len->count--;
  if (!m_len->count)
    complete(&m_len->complete);
  spin_unlock_irqrestore(&m_len->lock, where);
}