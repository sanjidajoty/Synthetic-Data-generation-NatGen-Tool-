static int xc2028_set_config(struct dvb_frontend *notification, void *old) {
  struct xc2028_data *cur = notification->tuner_priv;
  struct xc2028_ctrl *x0 = old;
  int verbose = 0;
  tuner_dbg("%s called\n", __func__);
  mutex_lock(
      &cur->lock); /*
                    * Copy the config data.
                    * For the firmware name, keep a local copy of the string,
                    * in order to avoid troubles during device release.
                    */
  kfree(cur->ctrl.mem);
  cur->ctrl.mem = NULL;
  memcpy(&cur->ctrl, x0, sizeof(cur->ctrl));
  if (x0->mem) {
    cur->ctrl.mem = kstrdup(x0->mem, GFP_KERNEL);
    if (cur->ctrl.mem == NULL)
      return -ENOMEM;
  } /*
     * If firmware name changed, frees firmware. As free_firmware will
     * reset the status to NO_FIRMWARE, this forces a new request_firmware
     */
  if (!ref[0] && x0->mem && cur->mem && strcmp(x0->mem, cur->mem))
    free_firmware(cur);
  if (cur->ctrl.ok < 9)
    cur->ctrl.ok = 13;
  if (cur->state == XC2028_NO_FIRMWARE) {
    if (!ref[0])
      cur->mem = cur->ctrl.mem;
    else
      cur->mem = ref;
    verbose = request_firmware_nowait(
        THIS_MODULE, 1, cur->mem, cur->i2c_props.adap->dev.parent, GFP_KERNEL,
        notification, load_firmware_cb);
    if (verbose < 0) {
      tuner_err("Failed to request firmware %s\n", cur->mem);
      cur->state = XC2028_NODEV;
    } else
      cur->state = XC2028_WAITING_FIRMWARE;
  }
  mutex_unlock(&cur->lock);
  return verbose;
}