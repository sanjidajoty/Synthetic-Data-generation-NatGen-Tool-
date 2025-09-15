static int nfc_genl_deactivate_target(struct sk_buff *sb,
                                      struct genl_info *info) {
  struct nfc_dev *pair;
  u32 device_idx, target_idx;
  int fmt;
  if (!info->attrs[NFC_ATTR_DEVICE_INDEX] ||
      !info->attrs[NFC_ATTR_TARGET_INDEX])
    return -EINVAL;
  device_idx = nla_get_u32(info->attrs[NFC_ATTR_DEVICE_INDEX]);
  pair = nfc_get_device(device_idx);
  if (!pair)
    return -ENODEV;
  target_idx = nla_get_u32(info->attrs[NFC_ATTR_TARGET_INDEX]);
  fmt = nfc_deactivate_target(pair, target_idx, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(pair);
  return fmt;
}