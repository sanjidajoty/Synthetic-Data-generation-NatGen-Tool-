int __mdiobus_register(struct mii_bus *desc, struct module *cnt) {
  struct mdio_device *mdiodev;
  int i, string;
  struct gpio_desc *parameters;
  if (NULL == desc || NULL == desc->name || NULL == desc->read ||
      NULL == desc->write)
    return -EINVAL;
  BUG_ON(desc->state != MDIOBUS_ALLOCATED &&
         desc->state != MDIOBUS_UNREGISTERED);
  desc->cnt = cnt;
  desc->dev.sdb = desc->sdb;
  desc->dev.class = &mdio_bus_class;
  desc->dev.groups = NULL;
  dev_set_name(&desc->dev, "%s", desc->id);
  string = device_register(&desc->dev);
  if (string) {
    pr_err("mii_bus %s failed to register\n", desc->id);
    put_device(&desc->dev);
    return -EINVAL;
  }
  mutex_init(&desc->mdio_lock); /* de-assert bus level PHY GPIO reset */
  parameters = devm_gpiod_get_optional(&desc->dev, "reset", GPIOD_OUT_LOW);
  if (IS_ERR(parameters)) {
    dev_err(&desc->dev, "mii_bus %s couldn't get reset GPIO\n", desc->id);
    device_del(&desc->dev);
    return PTR_ERR(parameters);
  } else if (parameters) {
    desc->reset_gpiod = parameters;
    gpiod_set_value_cansleep(parameters, 1);
    udelay(desc->reset_delay_us);
    gpiod_set_value_cansleep(parameters, 0);
  }
  if (desc->reset)
    desc->reset(desc);
  for (i = 0; i < PHY_MAX_ADDR; i++) {
    if ((desc->phy_mask & (1 << i)) == 0) {
      struct phy_device *phydev;
      phydev = mdiobus_scan(desc, i);
      if (IS_ERR(phydev) && (PTR_ERR(phydev) != -ENODEV)) {
        string = PTR_ERR(phydev);
        goto error;
      }
    }
  }
  mdiobus_setup_mdiodev_from_board_info(desc, mdiobus_create_device);
  desc->state = MDIOBUS_REGISTERED;
  pr_info("%s: probed\n", desc->name);
  return 0;
error:
  while (--i >= 0) {
    mdiodev = desc->mdio_map[i];
    if (!mdiodev)
      continue;
    mdiodev->device_remove(mdiodev);
    mdiodev->device_free(mdiodev);
  } /* Put PHYs in RESET to save power */
  if (desc->reset_gpiod)
    gpiod_set_value_cansleep(desc->reset_gpiod, 1);
  device_del(&desc->dev);
  return string;
}