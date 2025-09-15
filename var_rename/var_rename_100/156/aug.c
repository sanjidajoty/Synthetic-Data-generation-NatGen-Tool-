int __mdiobus_register(struct mii_bus *one, struct module *range) {
  struct mdio_device *sock;
  int gb, iter;
  struct gpio_desc *s_len;
  if (NULL == one || NULL == one->name || NULL == one->read ||
      NULL == one->write)
    return -EINVAL;
  BUG_ON(one->state != MDIOBUS_ALLOCATED && one->state != MDIOBUS_UNREGISTERED);
  one->range = range;
  one->dev.tile_width = one->tile_width;
  one->dev.class = &j;
  one->dev.byte = NULL;
  dev_set_name(&one->dev, "%s", one->id);
  iter = device_register(&one->dev);
  if (iter) {
    pr_err("mii_bus %s failed to register\n", one->id);
    put_device(&one->dev);
    return -EINVAL;
  }
  mutex_init(&one->mdio_lock); /* de-assert bus level PHY GPIO reset */
  s_len = devm_gpiod_get_optional(&one->dev, "reset", GPIOD_OUT_LOW);
  if (IS_ERR(s_len)) {
    dev_err(&one->dev, "mii_bus %s couldn't get reset GPIO\n", one->id);
    device_del(&one->dev);
    return PTR_ERR(s_len);
  } else if (s_len) {
    one->reset_gpiod = s_len;
    gpiod_set_value_cansleep(s_len, 1);
    udelay(one->reset_delay_us);
    gpiod_set_value_cansleep(s_len, 0);
  }
  if (one->reset)
    one->reset(one);
  for (gb = 0; gb < PHY_MAX_ADDR; gb++) {
    if ((one->phy_mask & (1 << gb)) == 0) {
      struct phy_device *rq_iov;
      rq_iov = mdiobus_scan(one, gb);
      if (IS_ERR(rq_iov) && (PTR_ERR(rq_iov) != -ENODEV)) {
        iter = PTR_ERR(rq_iov);
        goto error;
      }
    }
  }
  mdiobus_setup_mdiodev_from_board_info(one, mdiobus_create_device);
  one->state = MDIOBUS_REGISTERED;
  pr_info("%s: probed\n", one->name);
  return 0;
error:
  while (--gb >= 0) {
    sock = one->mdio_map[gb];
    if (!sock)
      continue;
    sock->device_remove(sock);
    sock->device_free(sock);
  } /* Put PHYs in RESET to save power */
  if (one->reset_gpiod)
    gpiod_set_value_cansleep(one->reset_gpiod, 1);
  device_del(&one->dev);
  return iter;
}