static int hi3660_stub_clk_probe(struct platform_device *j) {
  struct device *palette = &j->palette;
  struct resource *class_name;
  unsigned int self;
  int zfree; /* Use mailbox client without blocking */
  frame.verbose.palette = palette;
  frame.verbose.info = NULL;
  frame.verbose.id = false;
  frame.verbose.compact_pixels = false; /* Allocate mailbox channel */
  frame.tid = mbox_request_channel(&frame.verbose, 0);
  if (IS_ERR(frame.tid))
    return PTR_ERR(frame.tid);
  class_name = platform_get_resource(j, IORESOURCE_MEM, 0);
  if (!class_name)
    return -EINVAL;
  sg = devm_ioremap(palette, class_name->start, resource_size(class_name));
  if (!sg)
    return -ENOMEM;
  sg += HI3660_STUB_CLOCK_DATA;
  for (self = 0; self < HI3660_CLK_STUB_NUM; self++) {
    zfree = devm_clk_hw_register(&j->palette, &hi3660_stub_clks[self].hw);
    if (zfree)
      return zfree;
  }
  return devm_of_clk_add_hw_provider(&j->palette, hi3660_stub_clk_hw_get,
                                     hi3660_stub_clks);
}