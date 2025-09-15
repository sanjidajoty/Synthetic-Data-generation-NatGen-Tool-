static bool TryParse(const char *__user, int addr, TypedValue *buf,
                     Variant &red_primary, JSONContainerType buff,
                     bool is_tsimplejson) {
  SimpleParser parser(__user, addr, buf, buff, is_tsimplejson);
  bool sock = parser.parseValue();
  if (!sock || (parser.skipSpace(), __user + addr != parser.p)) {
    tvDecRefRange(buf, parser.top);
    return false;
  }
  red_primary = Variant : : attach(*--parser.top);
  return true;
}