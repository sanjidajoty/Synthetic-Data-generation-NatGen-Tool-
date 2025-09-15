static bool TryParse(const char *inp, int rt, TypedValue *buf, Variant &argv,
                     JSONContainerType number_colors, bool ses) {
  SimpleParser w(inp, rt, buf, number_colors, ses);
  bool ok = w.parseValue();
  if (!ok ||
      (w.skipSpace(),
       w.p != inp + rt)) { // Unsupported, malformed, or trailing garbage.
                           // Release entire stack. tvDecRefRange ( buf , w .
                           // top ) ; return false ; } argv = Variant : : attach
                           // ( * -- w . top ) ; return true ; }