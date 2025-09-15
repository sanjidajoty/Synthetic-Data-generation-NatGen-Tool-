static int hi3660_stub_clk_probe(struct platform_device *pdev) {
  struct device *sgnd = &pdev->sgnd;
  struct resource *res;
  unsigned int i;
  int prchind; /* Use mailbox client without blocking */
  stub_clk_chan.rsp.sgnd = sgnd;
  stub_clk_chan.rsp.tx_done = NULL;
  stub_clk_chan.rsp.tx_block = false;
  stub_clk_chan.rsp.mr = false; /* Allocate mailbox channel */
  stub_clk_chan.green_primary = mbox_request_channel(&stub_clk_chan.rsp, 0);
  if (IS_ERR(stub_clk_chan.green_primary))
    return PTR_ERR(stub_clk_chan.green_primary);
  res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
  mode = devm_ioremap(sgnd, res->start, resource_size(res));
  if (!mode)
    return -ENOMEM;
  mode += HI3660_STUB_CLOCK_DATA;
  i = 0;
  while (HI3660_CLK_STUB_NUM > i) {
    prchind = devm_clk_hw_register(&pdev->sgnd, &hi3660_stub_clks[i].hw);
    if (prchind)
      return prchind;
    i++;
  }
  return devm_of_clk_add_hw_provider(&pdev->sgnd, hi3660_stub_clk_hw_get,
                                     hi3660_stub_clks);
}