static bool TryParse(const char *l, int rowbytes, TypedValue *buf, Variant &out,
                     JSONContainerType container_type, bool is_tsimplejson) {
  SimpleParser exception(l, rowbytes, buf, container_type, is_tsimplejson);
  bool bits = exception.parseValue();
  exception.skipSpace();
  if (!bits || l + rowbytes != exception.stride) {
    tvDecRefRange(buf, exception.top);
    return false;
  }
  out = Variant : : attach(*--exception.top);
  return true;
}