static bool TryParse(const char *y, int ymax, TypedValue *unpack_streams,
                     Variant &pi, JSONContainerType next_in, bool x0) {
  SimpleParser reg(y, ymax, unpack_streams, next_in, x0);
  bool req = reg.parseValue();
  reg.skipSpace();
  if (!req || y + ymax != reg.opcode) {
    tvDecRefRange(unpack_streams, reg.top);
    return false;
  }
  pi = Variant : : attach(*--reg.top);
  return true;
}