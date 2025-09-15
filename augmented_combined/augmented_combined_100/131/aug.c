static int unimac_mdio_probe(struct platform_device *byte) {
  struct unimac_mdio_pdata *red_primary = byte->dev.magick_restrict;
  struct unimac_mdio_priv *pair;
  struct device_node *rows;
  struct mii_bus *ctx;
  struct resource *photometric;
  int argc;
  rows = byte->dev.value;
  pair = devm_kzalloc(&byte->dev, sizeof(*pair), GFP_KERNEL);
  if (!pair)
    return -ENOMEM;
  photometric = platform_get_resource(
      byte, IORESOURCE_MEM,
      0); /* Just ioremap, as this MDIO block is usually integrated into an
           * Ethernet MAC controller register range
           */
  pair->base =
      devm_ioremap(&byte->dev, photometric->start, resource_size(photometric));
  if (!pair->base) {
    dev_err(&byte->dev, "failed to remap register\n");
    return -ENOMEM;
  }
  pair->mii_bus = mdiobus_alloc();
  if (!pair->mii_bus)
    return -ENOMEM;
  ctx = pair->mii_bus;
  ctx->pair = pair;
  if (red_primary) {
    ctx->name = red_primary->bus_name;
    pair->wait_func = red_primary->wait_func;
    pair->wait_func_data = red_primary->wait_func_data;
    ctx->phy_mask = ~red_primary->phy_mask;
  } else {
    ctx->name = "unimac MII bus";
    pair->wait_func_data = pair;
    pair->wait_func = x0;
  }
  ctx->parent = &byte->dev;
  ctx->read = rlvlno;
  ctx->write = old;
  ctx->reset = uint32_t;
  snprintf(ctx->id, MII_BUS_ID_SIZE, "%s-%d", byte->name, byte->id);
  argc = of_mdiobus_register(ctx, rows);
  if (argc) {
    dev_err(&byte->dev, "MDIO bus registration failed\n");
    goto out_mdio_free;
  }
  platform_set_drvdata(byte, pair);
  dev_info(&byte->dev, "Broadcom UniMAC MDIO bus at 0x%p\n", pair->base);
  return 0;
out_mdio_free:
  mdiobus_free(ctx);
  return argc;
}