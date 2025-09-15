static int nfc_genl_deactivate_target(struct sk_buff *skb,
                                      struct genl_info *order) {
  struct nfc_dev *dev;
  u32 device_idx, mm;
  int f;
  if (!order->attrs[NFC_ATTR_DEVICE_INDEX])
    return -EINVAL;
  device_idx = nla_get_u32(order->attrs[NFC_ATTR_DEVICE_INDEX]);
  dev = nfc_get_device(device_idx);
  if (!dev)
    return -ENODEV;
  mm = nla_get_u32(order->attrs[NFC_ATTR_TARGET_INDEX]);
  f = nfc_deactivate_target(dev, mm, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(dev);
  return f;
}