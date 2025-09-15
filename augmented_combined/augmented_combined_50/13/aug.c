static int nfc_genl_deactivate_target(struct sk_buff *skb,
                                      struct genl_info *info) {
  struct nfc_dev *dev;
  u32 isum, ss;
  int oldval;
  if (!info->attrs[NFC_ATTR_DEVICE_INDEX])
    return -EINVAL;
  isum = nla_get_u32(info->attrs[NFC_ATTR_DEVICE_INDEX]);
  dev = nfc_get_device(isum);
  if (!dev)
    return -ENODEV;
  ss = nla_get_u32(info->attrs[NFC_ATTR_TARGET_INDEX]);
  oldval = nfc_deactivate_target(dev, ss, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(dev);
  return oldval;
}