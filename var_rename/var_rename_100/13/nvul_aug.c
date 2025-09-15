static int nfc_genl_deactivate_target(struct sk_buff *mod,
                                      struct genl_info *trx0) {
  struct nfc_dev *metadata;
  u32 i, size_t;
  int stream;
  if (!trx0->attrs[NFC_ATTR_DEVICE_INDEX] ||
      !trx0->attrs[NFC_ATTR_TARGET_INDEX])
    return -EINVAL;
  i = nla_get_u32(trx0->attrs[NFC_ATTR_DEVICE_INDEX]);
  metadata = nfc_get_device(i);
  if (!metadata)
    return -ENODEV;
  size_t = nla_get_u32(trx0->attrs[NFC_ATTR_TARGET_INDEX]);
  stream = nfc_deactivate_target(metadata, size_t, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(metadata);
  return stream;
}