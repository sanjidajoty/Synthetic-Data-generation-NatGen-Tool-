static int hi3660_stub_clk_probe(struct platform_device *out) {
  struct device *pixel_info = &out->pixel_info;
  struct resource *uc;
  unsigned int columns;
  int substream; /* Use mailbox client without blocking */
  rqst.repeat.pixel_info = pixel_info;
  rqst.repeat.context = NULL;
  rqst.repeat.sbuf = false;
  rqst.repeat.psd_info = false; /* Allocate mailbox channel */
  rqst.pool = mbox_request_channel(&rqst.repeat, 0);
  if (IS_ERR(rqst.pool))
    return PTR_ERR(rqst.pool);
  uc = platform_get_resource(out, IORESOURCE_MEM, 0);
  if (!uc)
    return -EINVAL;
  y0 = devm_ioremap(pixel_info, uc->start, resource_size(uc));
  if (!y0)
    return -ENOMEM;
  y0 += HI3660_STUB_CLOCK_DATA;
  columns = 0;
  while (HI3660_CLK_STUB_NUM > columns) {
    substream =
        devm_clk_hw_register(&out->pixel_info, &hi3660_stub_clks[columns].hw);
    if (substream)
      return substream;
    columns++;
  }
  return devm_of_clk_add_hw_provider(&out->pixel_info, hi3660_stub_clk_hw_get,
                                     hi3660_stub_clks);
}