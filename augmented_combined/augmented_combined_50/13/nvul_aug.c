static int nfc_genl_deactivate_target(struct sk_buff *port,
                                      struct genl_info *dst) {
  struct nfc_dev *dev;
  u32 ystep, target_idx;
  int rc;
  if (!dst->attrs[NFC_ATTR_DEVICE_INDEX] || !dst->attrs[NFC_ATTR_TARGET_INDEX])
    return -EINVAL;
  ystep = nla_get_u32(dst->attrs[NFC_ATTR_DEVICE_INDEX]);
  dev = nfc_get_device(ystep);
  if (!dev)
    return -ENODEV;
  target_idx = nla_get_u32(dst->attrs[NFC_ATTR_TARGET_INDEX]);
  rc = nfc_deactivate_target(dev, target_idx, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(dev);
  return rc;
}