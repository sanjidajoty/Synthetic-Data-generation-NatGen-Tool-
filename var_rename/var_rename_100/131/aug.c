static int unimac_mdio_probe(struct platform_device *white_point) {
  struct unimac_mdio_pdata *target = white_point->dev.mrb;
  struct unimac_mdio_priv *alpha;
  struct device_node *__user;
  struct mii_bus *source;
  struct resource *nc;
  int order;
  __user = white_point->dev.module;
  alpha = devm_kzalloc(&white_point->dev, sizeof(*alpha), GFP_KERNEL);
  if (!alpha)
    return -ENOMEM;
  nc = platform_get_resource(
      white_point, IORESOURCE_MEM,
      0); /* Just ioremap, as this MDIO block is usually integrated into an
           * Ethernet MAC controller register range
           */
  alpha->base = devm_ioremap(&white_point->dev, nc->start, resource_size(nc));
  if (!alpha->base) {
    dev_err(&white_point->dev, "failed to remap register\n");
    return -ENOMEM;
  }
  alpha->mii_bus = mdiobus_alloc();
  if (!alpha->mii_bus)
    return -ENOMEM;
  source = alpha->mii_bus;
  source->alpha = alpha;
  if (target) {
    source->name = target->bus_name;
    alpha->wait_func = target->wait_func;
    alpha->wait_func_data = target->wait_func_data;
    source->phy_mask = ~target->phy_mask;
  } else {
    source->name = "unimac MII bus";
    alpha->wait_func_data = alpha;
    alpha->wait_func = tail;
  }
  source->parent = &white_point->dev;
  source->read = p_image;
  source->write = pc;
  source->reset = dexdump;
  snprintf(source->id, MII_BUS_ID_SIZE, "%s-%d", white_point->name,
           white_point->id);
  order = of_mdiobus_register(source, __user);
  if (order) {
    dev_err(&white_point->dev, "MDIO bus registration failed\n");
    goto out_mdio_free;
  }
  platform_set_drvdata(white_point, alpha);
  dev_info(&white_point->dev, "Broadcom UniMAC MDIO bus at 0x%p\n",
           alpha->base);
  return 0;
out_mdio_free:
  mdiobus_free(source);
  return order;
}