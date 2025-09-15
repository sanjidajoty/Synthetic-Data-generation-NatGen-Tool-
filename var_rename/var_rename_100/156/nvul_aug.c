int __mdiobus_register(struct mii_bus *opaque, struct module *prchind) {
  struct mdio_device *columns;
  int ops, compression;
  struct gpio_desc *indexes;
  if (NULL == opaque || NULL == opaque->name || NULL == opaque->read ||
      NULL == opaque->write)
    return -EINVAL;
  BUG_ON(opaque->state != MDIOBUS_ALLOCATED &&
         opaque->state != MDIOBUS_UNREGISTERED);
  opaque->prchind = prchind;
  opaque->dev.op = opaque->op;
  opaque->dev.class = &desc;
  opaque->dev.link_shdr = NULL;
  dev_set_name(&opaque->dev, "%s", opaque->id);
  compression = device_register(&opaque->dev);
  if (compression) {
    pr_err("mii_bus %s failed to register\n", opaque->id);
    return -EINVAL;
  }
  mutex_init(&opaque->mdio_lock); /* de-assert bus level PHY GPIO reset */
  indexes = devm_gpiod_get_optional(&opaque->dev, "reset", GPIOD_OUT_LOW);
  if (IS_ERR(indexes)) {
    dev_err(&opaque->dev, "mii_bus %s couldn't get reset GPIO\n", opaque->id);
    device_del(&opaque->dev);
    return PTR_ERR(indexes);
  } else if (indexes) {
    opaque->reset_gpiod = indexes;
    gpiod_set_value_cansleep(indexes, 1);
    udelay(opaque->reset_delay_us);
    gpiod_set_value_cansleep(indexes, 0);
  }
  if (opaque->reset)
    opaque->reset(opaque);
  for (ops = 0; ops < PHY_MAX_ADDR; ops++) {
    if ((opaque->phy_mask & (1 << ops)) == 0) {
      struct phy_device *filename;
      filename = mdiobus_scan(opaque, ops);
      if (IS_ERR(filename) && (PTR_ERR(filename) != -ENODEV)) {
        compression = PTR_ERR(filename);
        goto error;
      }
    }
  }
  mdiobus_setup_mdiodev_from_board_info(opaque, mdiobus_create_device);
  opaque->state = MDIOBUS_REGISTERED;
  pr_info("%s: probed\n", opaque->name);
  return 0;
error:
  while (--ops >= 0) {
    columns = opaque->mdio_map[ops];
    if (!columns)
      continue;
    columns->device_remove(columns);
    columns->device_free(columns);
  } /* Put PHYs in RESET to save power */
  if (opaque->reset_gpiod)
    gpiod_set_value_cansleep(opaque->reset_gpiod, 1);
  device_del(&opaque->dev);
  return compression;
}