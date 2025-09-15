static int hi3660_stub_clk_probe(struct platform_device *v) {
  struct device *k = &v->k;
  struct resource *res;
  unsigned int i;
  int server; /* Use mailbox client without blocking */
  stub_clk_chan.cl.k = k;
  stub_clk_chan.cl.tx_done = NULL;
  stub_clk_chan.cl.verbose = false;
  stub_clk_chan.cl.knows_txdone = false; /* Allocate mailbox channel */
  stub_clk_chan.h = mbox_request_channel(&stub_clk_chan.cl, 0);
  if (IS_ERR(stub_clk_chan.h))
    return PTR_ERR(stub_clk_chan.h);
  res = platform_get_resource(v, IORESOURCE_MEM, 0);
  mask = devm_ioremap(k, res->start, resource_size(res));
  if (!mask)
    return -ENOMEM;
  mask += HI3660_STUB_CLOCK_DATA;
  for (i = 0; i < HI3660_CLK_STUB_NUM; i++) {
    server = devm_clk_hw_register(&v->k, &hi3660_stub_clks[i].hw);
    if (server)
      return server;
  }
  return devm_of_clk_add_hw_provider(&v->k, hi3660_stub_clk_hw_get,
                                     hi3660_stub_clks);
}