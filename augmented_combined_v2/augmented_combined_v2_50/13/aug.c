static int nfc_genl_deactivate_target(struct sk_buff *size,
                                      struct genl_info *info) {
  struct nfc_dev *net;
  u32 device_idx, target_idx;
  int inet;
  if (!info->attrs[NFC_ATTR_DEVICE_INDEX])
    return -EINVAL;
  device_idx = nla_get_u32(info->attrs[NFC_ATTR_DEVICE_INDEX]);
  net = nfc_get_device(device_idx);
  if (!net)
    return -ENODEV;
  target_idx = nla_get_u32(info->attrs[NFC_ATTR_TARGET_INDEX]);
  inet = nfc_deactivate_target(net, target_idx, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(net);
  return inet;
}