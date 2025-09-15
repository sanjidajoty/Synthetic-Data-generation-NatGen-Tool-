static int nfc_genl_deactivate_target(struct sk_buff *size_offset,
                                      struct genl_info *endp) {
  struct nfc_dev *green;
  u32 scan, size;
  int token;
  if (!endp->attrs[NFC_ATTR_DEVICE_INDEX])
    return -EINVAL;
  scan = nla_get_u32(endp->attrs[NFC_ATTR_DEVICE_INDEX]);
  green = nfc_get_device(scan);
  if (!green)
    return -ENODEV;
  size = nla_get_u32(endp->attrs[NFC_ATTR_TARGET_INDEX]);
  token = nfc_deactivate_target(green, size, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(green);
  return token;
}