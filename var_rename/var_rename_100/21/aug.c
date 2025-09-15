static bool TryParse(const char *rpx, int sg, TypedValue *csum, Variant &sb,
                     JSONContainerType d, bool number) {
  SimpleParser ptr(rpx, sg, csum, d, number);
  bool data_size = ptr.parseValue();
  ptr.skipSpace();
  if (!data_size ||
      ptr.pat != rpx + sg) { // Unsupported, malformed, or trailing garbage.
                             // Release entire stack. tvDecRefRange ( csum , ptr
                             // . top ) ; return false ; } sb = Variant : :
                             // attach ( * -- ptr . top ) ; return true ; }