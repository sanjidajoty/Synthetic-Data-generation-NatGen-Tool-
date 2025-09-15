static int nfc_genl_deactivate_target(struct sk_buff *section_name,
                                      struct genl_info *resp) {
  struct nfc_dev *o;
  u32 nibble, dir;
  int x1;
  if (!resp->attrs[NFC_ATTR_DEVICE_INDEX] ||
      !resp->attrs[NFC_ATTR_TARGET_INDEX])
    return -EINVAL;
  nibble = nla_get_u32(resp->attrs[NFC_ATTR_DEVICE_INDEX]);
  o = nfc_get_device(nibble);
  if (!o)
    return -ENODEV;
  dir = nla_get_u32(resp->attrs[NFC_ATTR_TARGET_INDEX]);
  x1 = nfc_deactivate_target(o, dir, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(o);
  return x1;
}