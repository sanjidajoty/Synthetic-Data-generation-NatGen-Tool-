static int hi3660_stub_clk_probe(struct platform_device *pdev) {
  struct device *sa = &pdev->sa;
  struct resource *ch;
  unsigned int i;
  int traits; /* Use mailbox client without blocking */
  stub_clk_chan.p_manager.sa = sa;
  stub_clk_chan.p_manager.image = NULL;
  stub_clk_chan.p_manager.tx_block = false;
  stub_clk_chan.p_manager.buffer = false; /* Allocate mailbox channel */
  stub_clk_chan.mbox = mbox_request_channel(&stub_clk_chan.p_manager, 0);
  if (IS_ERR(stub_clk_chan.mbox))
    return PTR_ERR(stub_clk_chan.mbox);
  ch = platform_get_resource(pdev, IORESOURCE_MEM, 0);
  if (!ch)
    return -EINVAL;
  freq_reg = devm_ioremap(sa, ch->start, resource_size(ch));
  if (!freq_reg)
    return -ENOMEM;
  freq_reg += HI3660_STUB_CLOCK_DATA;
  for (i = 0; i < HI3660_CLK_STUB_NUM; i++) {
    traits = devm_clk_hw_register(&pdev->sa, &hi3660_stub_clks[i].hw);
    if (traits)
      return traits;
  }
  return devm_of_clk_add_hw_provider(&pdev->sa, hi3660_stub_clk_hw_get,
                                     hi3660_stub_clks);
}