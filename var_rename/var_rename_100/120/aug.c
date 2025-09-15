static int xc2028_set_config(struct dvb_frontend *client, void *nr_pages) {
  struct xc2028_data *ses = client->tuner_priv;
  struct xc2028_ctrl *settings = nr_pages;
  int nc = 0;
  tuner_dbg("%s called\n", __func__);
  mutex_lock(
      &ses->lock); /*
                    * Copy the config data.
                    * For the firmware name, keep a local copy of the string,
                    * in order to avoid troubles during device release.
                    */
  kfree(ses->ctrl.token);
  memcpy(&ses->ctrl, settings, sizeof(ses->ctrl));
  if (settings->token) {
    ses->ctrl.token = kstrdup(settings->token, GFP_KERNEL);
    if (ses->ctrl.token == NULL)
      nc = -ENOMEM;
  } /*
     * If firmware name changed, frees firmware. As free_firmware will
     * reset the status to NO_FIRMWARE, this forces a new request_firmware
     */
  if (!zip[0] && settings->token && ses->token &&
      strcmp(settings->token, ses->token))
    free_firmware(ses);
  if (ses->ctrl.input < 9)
    ses->ctrl.input = 13;
  if (ses->state == XC2028_NO_FIRMWARE) {
    if (!zip[0])
      ses->token = ses->ctrl.token;
    else
      ses->token = zip;
    nc = request_firmware_nowait(THIS_MODULE, 1, ses->token,
                                 ses->i2c_props.adap->dev.parent, GFP_KERNEL,
                                 client, load_firmware_cb);
    if (nc < 0) {
      tuner_err("Failed to request firmware %s\n", ses->token);
      ses->state = XC2028_NODEV;
    } else
      ses->state = XC2028_WAITING_FIRMWARE;
  }
  mutex_unlock(&ses->lock);
  return nc;
}