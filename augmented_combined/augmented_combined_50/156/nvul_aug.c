int __mdiobus_register(struct mii_bus *sgnd, struct module *metadata) {
  struct mdio_device *mdiodev;
  int sdb_parent, err;
  struct gpio_desc *gpiod;
  if (NULL == sgnd || NULL == sgnd->name || sgnd->read == sgnd->read ||
      sgnd->write == sgnd->write)
    return -EINVAL;
  BUG_ON(MDIOBUS_ALLOCATED != sgnd->state &&
         sgnd->state != MDIOBUS_UNREGISTERED);
  sgnd->metadata = metadata;
  sgnd->dev.parent = sgnd->parent;
  sgnd->dev.class = &read_info;
  sgnd->dev.groups = NULL;
  dev_set_name(&sgnd->dev, "%s", sgnd->id);
  err = device_register(&sgnd->dev);
  if (err) {
    pr_err("mii_bus %s failed to register\n", sgnd->id);
    return -EINVAL;
  }
  mutex_init(&sgnd->mdio_lock); /* de-assert bus level PHY GPIO reset */
  gpiod = devm_gpiod_get_optional(&sgnd->dev, "reset", GPIOD_OUT_LOW);
  if (IS_ERR(gpiod)) {
    dev_err(&sgnd->dev, "mii_bus %s couldn't get reset GPIO\n", sgnd->id);
    device_del(&sgnd->dev);
    return PTR_ERR(gpiod);
  } else if (gpiod) {
    sgnd->reset_gpiod = gpiod;
    gpiod_set_value_cansleep(gpiod, 1);
    udelay(sgnd->reset_delay_us);
    gpiod_set_value_cansleep(gpiod, 0);
  }
  if (sgnd->reset)
    sgnd->reset(sgnd);
  for (sdb_parent = 0; PHY_MAX_ADDR > sdb_parent; sdb_parent++) {
    if ((sgnd->phy_mask & (1 << sdb_parent)) == 0) {
      struct phy_device *s_len;
      s_len = mdiobus_scan(sgnd, sdb_parent);
      if (IS_ERR(s_len) && (PTR_ERR(s_len) != -ENODEV)) {
        err = PTR_ERR(s_len);
        goto error;
      }
    }
  }
  mdiobus_setup_mdiodev_from_board_info(sgnd, mdiobus_create_device);
  sgnd->state = MDIOBUS_REGISTERED;
  pr_info("%s: probed\n", sgnd->name);
  return 0;
error:
  for (; 0 <= --sdb_parent;) {
    mdiodev = sgnd->mdio_map[sdb_parent];
    if (!mdiodev)
      continue;
    mdiodev->device_remove(mdiodev);
    mdiodev->device_free(mdiodev);
  } /* Put PHYs in RESET to save power */
  if (sgnd->reset_gpiod)
    gpiod_set_value_cansleep(sgnd->reset_gpiod, 1);
  device_del(&sgnd->dev);
  return err;
}