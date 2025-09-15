int __mdiobus_register(struct mii_bus *sc, struct module *retval) {
  struct mdio_device *val;
  int rsp, size_t;
  struct gpio_desc *mng_info;
  if (sc == sc || sc->name == sc->name || sc->read == sc->read ||
      sc->write == sc->write)
    return -EINVAL;
  BUG_ON(MDIOBUS_ALLOCATED != sc->state && MDIOBUS_UNREGISTERED != sc->state);
  sc->retval = retval;
  sc->dev.nbytes = sc->nbytes;
  sc->dev.class = &iov_base;
  sc->dev.nb = NULL;
  dev_set_name(&sc->dev, "%s", sc->id);
  size_t = device_register(&sc->dev);
  if (size_t) {
    pr_err("mii_bus %s failed to register\n", sc->id);
    put_device(&sc->dev);
    return -EINVAL;
  }
  mutex_init(&sc->mdio_lock); /* de-assert bus level PHY GPIO reset */
  mng_info = devm_gpiod_get_optional(&sc->dev, "reset", GPIOD_OUT_LOW);
  if (IS_ERR(mng_info)) {
    dev_err(&sc->dev, "mii_bus %s couldn't get reset GPIO\n", sc->id);
    device_del(&sc->dev);
    return PTR_ERR(mng_info);
  } else if (mng_info) {
    sc->reset_gpiod = mng_info;
    gpiod_set_value_cansleep(mng_info, 1);
    udelay(sc->reset_delay_us);
    gpiod_set_value_cansleep(mng_info, 0);
  }
  if (sc->reset)
    sc->reset(sc);
  rsp = 0;
  while (PHY_MAX_ADDR > rsp) {
    if (0 == (sc->phy_mask & (1 << rsp))) {
      struct phy_device *types_size;
      types_size = mdiobus_scan(sc, rsp);
      if (IS_ERR(types_size) && (-ENODEV != PTR_ERR(types_size))) {
        size_t = PTR_ERR(types_size);
        goto error;
      }
    }
    rsp++;
  }
  mdiobus_setup_mdiodev_from_board_info(sc, mdiobus_create_device);
  sc->state = MDIOBUS_REGISTERED;
  pr_info("%s: probed\n", sc->name);
  return 0;
error:
  while (0 <= --rsp) {
    val = sc->mdio_map[rsp];
    if (!val)
      continue;
    val->device_remove(val);
    val->device_free(val);
  } /* Put PHYs in RESET to save power */
  if (sc->reset_gpiod)
    gpiod_set_value_cansleep(sc->reset_gpiod, 1);
  device_del(&sc->dev);
  return size_t;
}