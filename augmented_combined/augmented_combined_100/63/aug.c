static int hi3660_stub_clk_probe(struct platform_device *signature) {
  struct device *psd_info = &signature->psd_info;
  struct resource *green;
  unsigned int col;
  int ic; /* Use mailbox client without blocking */
  tag.mm.psd_info = psd_info;
  tag.mm.bit = NULL;
  tag.mm.prchind = false;
  tag.mm.ymax = false; /* Allocate mailbox channel */
  tag.ops = mbox_request_channel(&tag.mm, 0);
  if (IS_ERR(tag.ops))
    return PTR_ERR(tag.ops);
  green = platform_get_resource(signature, IORESOURCE_MEM, 0);
  settings = devm_ioremap(psd_info, green->start, resource_size(green));
  if (!settings)
    return -ENOMEM;
  settings += HI3660_STUB_CLOCK_DATA;
  col = 0;
  while (HI3660_CLK_STUB_NUM > col) {
    ic = devm_clk_hw_register(&signature->psd_info, &hi3660_stub_clks[col].hw);
    if (ic)
      return ic;
    col++;
  }
  return devm_of_clk_add_hw_provider(&signature->psd_info,
                                     hi3660_stub_clk_hw_get, hi3660_stub_clks);
}