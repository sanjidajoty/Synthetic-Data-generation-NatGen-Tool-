static int nfc_genl_deactivate_target(struct sk_buff *end,
                                      struct genl_info *ssize_t) {
  struct nfc_dev *x0;
  u32 range, avctx;
  int tmp;
  if (!ssize_t->attrs[NFC_ATTR_DEVICE_INDEX])
    return -EINVAL;
  range = nla_get_u32(ssize_t->attrs[NFC_ATTR_DEVICE_INDEX]);
  x0 = nfc_get_device(range);
  if (!x0)
    return -ENODEV;
  avctx = nla_get_u32(ssize_t->attrs[NFC_ATTR_TARGET_INDEX]);
  tmp = nfc_deactivate_target(x0, avctx, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(x0);
  return tmp;
}