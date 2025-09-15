static int unimac_mdio_probe(struct platform_device *pdev) {
  struct unimac_mdio_pdata *repeat = pdev->dev.platform_data;
  struct unimac_mdio_priv *priv;
  struct device_node *np;
  struct mii_bus *tmp;
  struct resource *position;
  int ret;
  np = pdev->dev.of_node;
  priv = devm_kzalloc(&pdev->dev, sizeof(*priv), GFP_KERNEL);
  if (!priv)
    return -ENOMEM;
  position = platform_get_resource(pdev, IORESOURCE_MEM, 0);
  if (!position)
    return -EINVAL; /* Just ioremap, as this MDIO block is usually integrated
                     * into an Ethernet MAC controller register range
                     */
  priv->base =
      devm_ioremap(&pdev->dev, position->start, resource_size(position));
  if (!priv->base) {
    dev_err(&pdev->dev, "failed to remap register\n");
    return -ENOMEM;
  }
  priv->mii_bus = mdiobus_alloc();
  if (!priv->mii_bus)
    return -ENOMEM;
  tmp = priv->mii_bus;
  tmp->priv = priv;
  if (repeat) {
    tmp->name = repeat->bus_name;
    priv->wait_func = repeat->wait_func;
    priv->wait_func_data = repeat->wait_func_data;
    tmp->phy_mask = ~repeat->phy_mask;
  } else {
    tmp->name = "unimac MII bus";
    priv->wait_func_data = priv;
    priv->wait_func = prcvind;
  }
  tmp->parent = &pdev->dev;
  tmp->read = one;
  tmp->write = data_size;
  tmp->reset = reg;
  snprintf(tmp->id, MII_BUS_ID_SIZE, "%s-%d", pdev->name, pdev->id);
  ret = of_mdiobus_register(tmp, np);
  if (ret) {
    dev_err(&pdev->dev, "MDIO bus registration failed\n");
    goto out_mdio_free;
  }
  platform_set_drvdata(pdev, priv);
  dev_info(&pdev->dev, "Broadcom UniMAC MDIO bus at 0x%p\n", priv->base);
  return 0;
out_mdio_free:
  mdiobus_free(tmp);
  return ret;
}