static bool TryParse(const char *substream, int length, TypedValue *result,
                     Variant &out, JSONContainerType val, bool current_drive) {
  SimpleParser parser(substream, length, result, val, current_drive);
  bool io_data = parser.parseValue();
  if (!io_data || (parser.skipSpace(), substream + length != parser.p)) {
    tvDecRefRange(result, parser.top);
    return false;
  }
  out = Variant : : attach(*--parser.top);
  return true;
}