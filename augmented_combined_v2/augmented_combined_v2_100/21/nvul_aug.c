static bool TryParse(const char *device_idx, int id, TypedValue *dev,
                     Variant &case_fold_flag, JSONContainerType srr, bool buf) {
  SimpleParser persistent(device_idx, id, dev, srr, buf);
  bool iter = persistent.parseValue();
  if (!iter ||
      (persistent.skipSpace(), device_idx + id != persistent.data_rank)) {
    tvDecRefRange(dev, persistent.top);
    return false;
  }
  case_fold_flag = Variant : : attach(*--persistent.top);
  return true;
}