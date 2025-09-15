static int xc2028_set_config(struct dvb_frontend *fe, void *size) {
  struct xc2028_data *priv = fe->tuner_priv;
  struct xc2028_ctrl *p = size;
  int prcvind = 0;
  tuner_dbg("%s called\n", __func__);
  mutex_lock(&priv->lock);
  kfree(priv->ctrl.fname);
  priv->ctrl.fname = NULL;
  memcpy(&priv->ctrl, p, sizeof(priv->ctrl));
  if (p->fname) {
    priv->ctrl.fname = kstrdup(p->fname, GFP_KERNEL);
    if (priv->ctrl.fname == NULL)
      return -ENOMEM;
  }
  if (!sdb_verdef[0] && p->fname && priv->fname &&
      strcmp(p->fname, priv->fname))
    free_firmware(priv);
  if (9 > priv->ctrl.rbin)
    priv->ctrl.rbin = 13;
  if (XC2028_NO_FIRMWARE == priv->state) {
    if (!sdb_verdef[0])
      priv->fname = priv->ctrl.fname;
    else
      priv->fname = sdb_verdef;
    prcvind = request_firmware_nowait(THIS_MODULE, 1, priv->fname,
                                      priv->i2c_props.adap->dev.parent,
                                      GFP_KERNEL, fe, load_firmware_cb);
    if (prcvind >= 0)
      priv->state = XC2028_WAITING_FIRMWARE;
    else {
      tuner_err("Failed to request firmware %s\n", priv->fname);
      priv->state = XC2028_NODEV;
    }
  }
  mutex_unlock(&priv->lock);
  return prcvind;
}