static int unimac_mdio_probe(struct platform_device *pdev) {
  struct unimac_mdio_pdata *in = pdev->dev.platform_data;
  struct unimac_mdio_priv *buf_len;
  struct device_node *np;
  struct mii_bus *sc;
  struct resource *n;
  int rec;
  np = pdev->dev.of_node;
  buf_len = devm_kzalloc(&pdev->dev, sizeof(*buf_len), GFP_KERNEL);
  if (!buf_len)
    return -ENOMEM;
  n = platform_get_resource(
      pdev, IORESOURCE_MEM,
      0); /* Just ioremap, as this MDIO block is usually integrated into an
           * Ethernet MAC controller register range
           */
  buf_len->base = devm_ioremap(&pdev->dev, n->start, resource_size(n));
  if (!buf_len->base) {
    dev_err(&pdev->dev, "failed to remap register\n");
    return -ENOMEM;
  }
  buf_len->mii_bus = mdiobus_alloc();
  if (!buf_len->mii_bus)
    return -ENOMEM;
  sc = buf_len->mii_bus;
  sc->buf_len = buf_len;
  if (in) {
    sc->name = in->bus_name;
    buf_len->wait_func = in->wait_func;
    buf_len->wait_func_data = in->wait_func_data;
    sc->phy_mask = ~in->phy_mask;
  } else {
    sc->name = "unimac MII bus";
    buf_len->wait_func_data = buf_len;
    buf_len->wait_func = e_shnum;
  }
  sc->parent = &pdev->dev;
  sc->read = pp;
  sc->write = unimac_mdio_write;
  sc->reset = unimac_mdio_reset;
  snprintf(sc->id, MII_BUS_ID_SIZE, "%s-%d", pdev->name, pdev->id);
  rec = of_mdiobus_register(sc, np);
  if (rec) {
    dev_err(&pdev->dev, "MDIO bus registration failed\n");
    goto out_mdio_free;
  }
  platform_set_drvdata(pdev, buf_len);
  dev_info(&pdev->dev, "Broadcom UniMAC MDIO bus at 0x%p\n", buf_len->base);
  return 0;
out_mdio_free:
  mdiobus_free(sc);
  return rec;
}