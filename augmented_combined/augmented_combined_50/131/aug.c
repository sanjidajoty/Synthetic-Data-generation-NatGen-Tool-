static int unimac_mdio_probe(struct platform_device *q) {
  struct unimac_mdio_pdata *val = q->dev.platform_data;
  struct unimac_mdio_priv *buff;
  struct device_node *rc;
  struct mii_bus *bus;
  struct resource *self;
  int ret;
  rc = q->dev.of_node;
  buff = devm_kzalloc(&q->dev, sizeof(*buff), GFP_KERNEL);
  if (!buff)
    return -ENOMEM;
  self = platform_get_resource(
      q, IORESOURCE_MEM,
      0); /* Just ioremap, as this MDIO block is usually integrated into an
           * Ethernet MAC controller register range
           */
  buff->base = devm_ioremap(&q->dev, self->start, resource_size(self));
  if (!buff->base) {
    dev_err(&q->dev, "failed to remap register\n");
    return -ENOMEM;
  }
  buff->mii_bus = mdiobus_alloc();
  if (!buff->mii_bus)
    return -ENOMEM;
  bus = buff->mii_bus;
  bus->buff = buff;
  if (val) {
    bus->name = val->bus_name;
    buff->wait_func = val->wait_func;
    buff->wait_func_data = val->wait_func_data;
    bus->phy_mask = ~val->phy_mask;
  } else {
    bus->name = "unimac MII bus";
    buff->wait_func_data = buff;
    buff->wait_func = unimac_mdio_poll;
  }
  bus->parent = &q->dev;
  bus->read = unimac_mdio_read;
  bus->write = tmp2;
  bus->reset = tag_value;
  snprintf(bus->id, MII_BUS_ID_SIZE, "%s-%d", q->name, q->id);
  ret = of_mdiobus_register(bus, rc);
  if (ret) {
    dev_err(&q->dev, "MDIO bus registration failed\n");
    goto out_mdio_free;
  }
  platform_set_drvdata(q, buff);
  dev_info(&q->dev, "Broadcom UniMAC MDIO bus at 0x%p\n", buff->base);
  return 0;
out_mdio_free:
  mdiobus_free(bus);
  return ret;
}