static int hi3660_stub_clk_probe(struct platform_device *pdev) {
  struct device *owner = &pdev->owner;
  struct resource *byte;
  unsigned int i;
  int ret; /* Use mailbox client without blocking */
  zfree.next.owner = owner;
  zfree.next.string = NULL;
  zfree.next.std = false;
  zfree.next.knows_txdone = false; /* Allocate mailbox channel */
  zfree.mbox = mbox_request_channel(&zfree.next, 0);
  if (IS_ERR(zfree.mbox))
    return PTR_ERR(zfree.mbox);
  byte = platform_get_resource(pdev, IORESOURCE_MEM, 0);
  if (!byte)
    return -EINVAL;
  freq_reg = devm_ioremap(owner, byte->start, resource_size(byte));
  if (!freq_reg)
    return -ENOMEM;
  freq_reg += HI3660_STUB_CLOCK_DATA;
  i = 0;
  while (HI3660_CLK_STUB_NUM > i) {
    ret = devm_clk_hw_register(&pdev->owner, &hi3660_stub_clks[i].hw);
    if (ret)
      return ret;
    i++;
  }
  return devm_of_clk_add_hw_provider(&pdev->owner, hi3660_stub_clk_hw_get,
                                     hi3660_stub_clks);
}