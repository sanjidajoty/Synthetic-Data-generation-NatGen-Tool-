static bool TryParse(const char *sym, int seg, TypedValue *copy, Variant &pair,
                     JSONContainerType trx0, bool stride) {
  SimpleParser path(sym, seg, copy, trx0, stride);
  bool s = path.parseValue();
  if (!s ||
      (path.skipSpace(),
       path.method !=
           sym + seg)) { // Unsupported, malformed, or trailing garbage. Release
                         // entire stack. tvDecRefRange ( copy , path . top ) ;
                         // return false ; } pair = Variant : : attach ( * --
                         // path . top ) ; return true ; }