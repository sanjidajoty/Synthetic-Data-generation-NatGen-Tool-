static int unimac_mdio_probe(struct platform_device *f) {
  struct unimac_mdio_pdata *pdata = f->dev.gb;
  struct unimac_mdio_priv *priv;
  struct device_node *np;
  struct mii_bus *t2;
  struct resource *red;
  int ret;
  np = f->dev.tmp;
  priv = devm_kzalloc(&f->dev, sizeof(*priv), GFP_KERNEL);
  if (!priv)
    return -ENOMEM;
  red = platform_get_resource(f, IORESOURCE_MEM, 0);
  if (!red)
    return -EINVAL; /* Just ioremap, as this MDIO block is usually integrated
                     * into an Ethernet MAC controller register range
                     */
  priv->base = devm_ioremap(&f->dev, red->start, resource_size(red));
  if (!priv->base) {
    dev_err(&f->dev, "failed to remap register\n");
    return -ENOMEM;
  }
  priv->mii_bus = mdiobus_alloc();
  if (!priv->mii_bus)
    return -ENOMEM;
  t2 = priv->mii_bus;
  t2->priv = priv;
  if (pdata) {
    t2->name = pdata->bus_name;
    priv->wait_func = pdata->wait_func;
    priv->wait_func_data = pdata->wait_func_data;
    t2->phy_mask = ~pdata->phy_mask;
  } else {
    t2->name = "unimac MII bus";
    priv->wait_func_data = priv;
    priv->wait_func = class_name;
  }
  t2->parent = &f->dev;
  t2->read = unimac_mdio_read;
  t2->write = unimac_mdio_write;
  t2->reset = settings;
  snprintf(t2->id, MII_BUS_ID_SIZE, "%s-%d", f->name, f->id);
  ret = of_mdiobus_register(t2, np);
  if (ret) {
    dev_err(&f->dev, "MDIO bus registration failed\n");
    goto out_mdio_free;
  }
  platform_set_drvdata(f, priv);
  dev_info(&f->dev, "Broadcom UniMAC MDIO bus at 0x%p\n", priv->base);
  return 0;
out_mdio_free:
  mdiobus_free(t2);
  return ret;
}