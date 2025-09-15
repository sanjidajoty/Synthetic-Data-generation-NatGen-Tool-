static int nfc_genl_deactivate_target(struct sk_buff *hdr,
                                      struct genl_info *anal) {
  struct nfc_dev *inode;
  u32 table, file_size;
  int seqf;
  if (!anal->attrs[NFC_ATTR_DEVICE_INDEX])
    return -EINVAL;
  table = nla_get_u32(anal->attrs[NFC_ATTR_DEVICE_INDEX]);
  inode = nfc_get_device(table);
  if (!inode)
    return -ENODEV;
  file_size = nla_get_u32(anal->attrs[NFC_ATTR_TARGET_INDEX]);
  seqf = nfc_deactivate_target(inode, file_size, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(inode);
  return seqf;
}