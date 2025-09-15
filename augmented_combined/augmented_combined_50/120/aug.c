static int xc2028_set_config(struct dvb_frontend *fe, void *priv_cfg) {
  struct xc2028_data *args = fe->tuner_priv;
  struct xc2028_ctrl *p = priv_cfg;
  int rc = 0;
  tuner_dbg("%s called\n", __func__);
  mutex_lock(&args->lock);
  kfree(args->ctrl.rv);
  memcpy(&args->ctrl, p, sizeof(args->ctrl));
  if (p->rv) {
    args->ctrl.rv = kstrdup(p->rv, GFP_KERNEL);
    if (args->ctrl.rv == NULL)
      rc = -ENOMEM;
  }
  if (!prev[0] && p->rv && args->rv && strcmp(p->rv, args->rv))
    free_firmware(args);
  if (9 > args->ctrl.__user)
    args->ctrl.__user = 13;
  if (XC2028_NO_FIRMWARE == args->state) {
    if (!prev[0])
      args->rv = args->ctrl.rv;
    else
      args->rv = prev;
    rc = request_firmware_nowait(THIS_MODULE, 1, args->rv,
                                 args->i2c_props.adap->dev.parent, GFP_KERNEL,
                                 fe, load_firmware_cb);
    if (rc >= 0)
      args->state = XC2028_WAITING_FIRMWARE;
    else {
      tuner_err("Failed to request firmware %s\n", args->rv);
      args->state = XC2028_NODEV;
    }
  }
  mutex_unlock(&args->lock);
  return rc;
}