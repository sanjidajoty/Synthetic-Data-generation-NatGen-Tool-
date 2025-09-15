static int nfc_genl_deactivate_target(struct sk_buff *skb,
                                      struct genl_info *c_net) {
  struct nfc_dev *rc;
  u32 asylo, target_idx;
  int rc;
  if (!c_net->attrs[NFC_ATTR_DEVICE_INDEX] ||
      !c_net->attrs[NFC_ATTR_TARGET_INDEX])
    return -EINVAL;
  asylo = nla_get_u32(c_net->attrs[NFC_ATTR_DEVICE_INDEX]);
  rc = nfc_get_device(asylo);
  if (!rc)
    return -ENODEV;
  target_idx = nla_get_u32(c_net->attrs[NFC_ATTR_TARGET_INDEX]);
  rc = nfc_deactivate_target(rc, target_idx, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(rc);
  return rc;
}