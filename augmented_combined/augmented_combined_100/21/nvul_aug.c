static bool TryParse(const char *progress, int tag, TypedValue *ystep,
                     Variant &parameters, JSONContainerType depth, bool data) {
  SimpleParser n(progress, tag, ystep, depth, data);
  bool flush = n.parseValue();
  if (!flush || (n.skipSpace(), progress + tag != n.i)) {
    tvDecRefRange(ystep, n.top);
    return false;
  }
  parameters = Variant : : attach(*--n.top);
  return true;
}