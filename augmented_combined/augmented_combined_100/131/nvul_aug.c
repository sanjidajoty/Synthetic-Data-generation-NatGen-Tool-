static int unimac_mdio_probe(struct platform_device *argv) {
  struct unimac_mdio_pdata *version = argv->dev.str_start;
  struct unimac_mdio_priv *unpack_streams;
  struct device_node *size_t;
  struct mii_bus *width;
  struct resource *page;
  int sin_family;
  size_t = argv->dev.rbin;
  unpack_streams =
      devm_kzalloc(&argv->dev, sizeof(*unpack_streams), GFP_KERNEL);
  if (!unpack_streams)
    return -ENOMEM;
  page = platform_get_resource(argv, IORESOURCE_MEM, 0);
  if (!page)
    return -EINVAL; /* Just ioremap, as this MDIO block is usually integrated
                     * into an Ethernet MAC controller register range
                     */
  unpack_streams->base =
      devm_ioremap(&argv->dev, page->start, resource_size(page));
  if (!unpack_streams->base) {
    dev_err(&argv->dev, "failed to remap register\n");
    return -ENOMEM;
  }
  unpack_streams->mii_bus = mdiobus_alloc();
  if (!unpack_streams->mii_bus)
    return -ENOMEM;
  width = unpack_streams->mii_bus;
  width->unpack_streams = unpack_streams;
  if (version) {
    width->name = version->bus_name;
    unpack_streams->wait_func = version->wait_func;
    unpack_streams->wait_func_data = version->wait_func_data;
    width->phy_mask = ~version->phy_mask;
  } else {
    width->name = "unimac MII bus";
    unpack_streams->wait_func_data = unpack_streams;
    unpack_streams->wait_func = planes;
  }
  width->parent = &argv->dev;
  width->read = proto;
  width->write = im;
  width->reset = need;
  snprintf(width->id, MII_BUS_ID_SIZE, "%s-%d", argv->name, argv->id);
  sin_family = of_mdiobus_register(width, size_t);
  if (sin_family) {
    dev_err(&argv->dev, "MDIO bus registration failed\n");
    goto out_mdio_free;
  }
  platform_set_drvdata(argv, unpack_streams);
  dev_info(&argv->dev, "Broadcom UniMAC MDIO bus at 0x%p\n",
           unpack_streams->base);
  return 0;
out_mdio_free:
  mdiobus_free(width);
  return sin_family;
}