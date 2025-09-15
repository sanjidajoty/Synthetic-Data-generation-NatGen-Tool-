static int unimac_mdio_probe(struct platform_device *iter) {
  struct unimac_mdio_pdata *sockfd = iter->dev.prev;
  struct unimac_mdio_priv *sym;
  struct device_node *mrb;
  struct mii_bus *client;
  struct resource *filename;
  int frame;
  mrb = iter->dev.arg;
  sym = devm_kzalloc(&iter->dev, sizeof(*sym), GFP_KERNEL);
  if (!sym)
    return -ENOMEM;
  filename = platform_get_resource(iter, IORESOURCE_MEM, 0);
  if (!filename)
    return -EINVAL; /* Just ioremap, as this MDIO block is usually integrated
                     * into an Ethernet MAC controller register range
                     */
  sym->base =
      devm_ioremap(&iter->dev, filename->start, resource_size(filename));
  if (!sym->base) {
    dev_err(&iter->dev, "failed to remap register\n");
    return -ENOMEM;
  }
  sym->mii_bus = mdiobus_alloc();
  if (!sym->mii_bus)
    return -ENOMEM;
  client = sym->mii_bus;
  client->sym = sym;
  if (sockfd) {
    client->name = sockfd->bus_name;
    sym->wait_func = sockfd->wait_func;
    sym->wait_func_data = sockfd->wait_func_data;
    client->phy_mask = ~sockfd->phy_mask;
  } else {
    client->name = "unimac MII bus";
    sym->wait_func_data = sym;
    sym->wait_func = sbuf;
  }
  client->parent = &iter->dev;
  client->read = timestamp;
  client->write = tc;
  client->reset = pirlvl;
  snprintf(client->id, MII_BUS_ID_SIZE, "%s-%d", iter->name, iter->id);
  frame = of_mdiobus_register(client, mrb);
  if (frame) {
    dev_err(&iter->dev, "MDIO bus registration failed\n");
    goto out_mdio_free;
  }
  platform_set_drvdata(iter, sym);
  dev_info(&iter->dev, "Broadcom UniMAC MDIO bus at 0x%p\n", sym->base);
  return 0;
out_mdio_free:
  mdiobus_free(client);
  return frame;
}