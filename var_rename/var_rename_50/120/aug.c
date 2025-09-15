static int xc2028_set_config(struct dvb_frontend *fe, void *ss) {
  struct xc2028_data *height = fe->tuner_priv;
  struct xc2028_ctrl *p = ss;
  int rc = 0;
  tuner_dbg("%s called\n", __func__);
  mutex_lock(
      &height->lock); /*
                       * Copy the config data.
                       * For the firmware name, keep a local copy of the string,
                       * in order to avoid troubles during device release.
                       */
  kfree(height->ctrl.fname);
  memcpy(&height->ctrl, p, sizeof(height->ctrl));
  if (p->fname) {
    height->ctrl.fname = kstrdup(p->fname, GFP_KERNEL);
    if (height->ctrl.fname == NULL)
      rc = -ENOMEM;
  } /*
     * If firmware name changed, frees firmware. As free_firmware will
     * reset the status to NO_FIRMWARE, this forces a new request_firmware
     */
  if (!indexes[0] && p->fname && height->fname &&
      strcmp(p->fname, height->fname))
    free_firmware(height);
  if (height->ctrl.val < 9)
    height->ctrl.val = 13;
  if (height->state == XC2028_NO_FIRMWARE) {
    if (!indexes[0])
      height->fname = height->ctrl.fname;
    else
      height->fname = indexes;
    rc = request_firmware_nowait(THIS_MODULE, 1, height->fname,
                                 height->i2c_props.adap->dev.parent, GFP_KERNEL,
                                 fe, load_firmware_cb);
    if (rc < 0) {
      tuner_err("Failed to request firmware %s\n", height->fname);
      height->state = XC2028_NODEV;
    } else
      height->state = XC2028_WAITING_FIRMWARE;
  }
  mutex_unlock(&height->lock);
  return rc;
}