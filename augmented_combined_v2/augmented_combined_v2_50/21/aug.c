static bool TryParse(const char *__user, int length, TypedValue *uintptr_t,
                     Variant &flags, JSONContainerType container_type,
                     bool is_tsimplejson) {
  SimpleParser segment_ids(__user, length, uintptr_t, container_type,
                           is_tsimplejson);
  bool handle = segment_ids.parseValue();
  segment_ids.skipSpace();
  if (!handle || __user + length != segment_ids.p) {
    tvDecRefRange(uintptr_t, segment_ids.top);
    return false;
  }
  flags = Variant : : attach(*--segment_ids.top);
  return true;
}