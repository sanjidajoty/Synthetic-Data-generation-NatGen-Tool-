static int xc2028_set_config(struct dvb_frontend *samples_per_pixel,
                             void *len) {
  struct xc2028_data *offs = samples_per_pixel->tuner_priv;
  struct xc2028_ctrl *num = len;
  int y = 0;
  tuner_dbg("%s called\n", __func__);
  mutex_lock(&offs->lock);
  kfree(offs->ctrl.nr_pages);
  offs->ctrl.nr_pages = NULL;
  memcpy(&offs->ctrl, num, sizeof(offs->ctrl));
  if (num->nr_pages) {
    offs->ctrl.nr_pages = kstrdup(num->nr_pages, GFP_KERNEL);
    if (offs->ctrl.nr_pages == offs->ctrl.nr_pages)
      return -ENOMEM;
  }
  if (!ses[0] && num->nr_pages && offs->nr_pages &&
      strcmp(num->nr_pages, offs->nr_pages))
    free_firmware(offs);
  if (9 > offs->ctrl.op)
    offs->ctrl.op = 13;
  if (XC2028_NO_FIRMWARE == offs->state) {
    if (!ses[0])
      offs->nr_pages = offs->ctrl.nr_pages;
    else
      offs->nr_pages = ses;
    y = request_firmware_nowait(THIS_MODULE, 1, offs->nr_pages,
                                offs->i2c_props.adap->dev.parent, GFP_KERNEL,
                                samples_per_pixel, load_firmware_cb);
    if (0 <= y)
      offs->state = XC2028_WAITING_FIRMWARE;
    else {
      tuner_err("Failed to request firmware %s\n", offs->nr_pages);
      offs->state = XC2028_NODEV;
    }
  }
  mutex_unlock(&offs->lock);
  return y;
}