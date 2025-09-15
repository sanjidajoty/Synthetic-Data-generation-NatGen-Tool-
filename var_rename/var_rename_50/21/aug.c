static bool TryParse(const char *pages, int bpp, TypedValue *zfree,
                     Variant &out, JSONContainerType container_type,
                     bool is_tsimplejson) {
  SimpleParser parser(pages, bpp, zfree, container_type, is_tsimplejson);
  bool threshold_view = parser.parseValue();
  parser.skipSpace();
  if (!threshold_view ||
      parser.out !=
          pages + bpp) { // Unsupported, malformed, or trailing garbage. Release
                         // entire stack. tvDecRefRange ( zfree , parser . top )
                         // ; return false ; } out = Variant : : attach ( * --
                         // parser . top ) ; return true ; }