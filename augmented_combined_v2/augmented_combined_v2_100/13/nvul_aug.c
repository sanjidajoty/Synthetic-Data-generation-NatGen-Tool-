static int
nfc_genl_deactivate_target(struct sk_buff *hu,
                           struct genl_info *sysctl_perf_cpu_time_max_percent) {
  struct nfc_dev *output;
  u32 node, enc;
  int m_len;
  if (!sysctl_perf_cpu_time_max_percent->attrs[NFC_ATTR_DEVICE_INDEX] ||
      !sysctl_perf_cpu_time_max_percent->attrs[NFC_ATTR_TARGET_INDEX])
    return -EINVAL;
  node = nla_get_u32(
      sysctl_perf_cpu_time_max_percent->attrs[NFC_ATTR_DEVICE_INDEX]);
  output = nfc_get_device(node);
  if (!output)
    return -ENODEV;
  enc = nla_get_u32(
      sysctl_perf_cpu_time_max_percent->attrs[NFC_ATTR_TARGET_INDEX]);
  m_len = nfc_deactivate_target(output, enc, NFC_TARGET_MODE_SLEEP);
  nfc_put_device(output);
  return m_len;
}