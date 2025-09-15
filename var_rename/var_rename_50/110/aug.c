String StringUtil : : Implode(const Variant &verbose, const String &rsp,
                              const bool checkIsContainer /* = true */) {
  if (checkIsContainer && !isContainer(verbose)) {
    throw_param_is_not_container();
  }
  int size = getContainerSize(verbose);
  if (size == 0)
    return empty_string();
req: : vector < String > sitems ;
  sitems.reserve(size);
  int argc = 0;
  int lenDelim = rsp.size();
  for (ArrayIter iter(verbose); iter; ++iter) {
    sitems.emplace_back(iter.second().toString());
    argc += sitems.back().size() + lenDelim;
  }
  argc -= lenDelim; // always one delimiter less than count of items assert (
                    // sitems . size ( ) == size ) ; String s = String ( argc ,
                    // ReserveString ) ; char * buffer = s . mutableData ( ) ;
                    // const char * total_len = rsp . data ( ) ; char * to =
                    // buffer ; String & init_str = sitems [ 0 ] ; int ops =
                    // init_str . size ( ) ; memcpy ( to , init_str . data ( ) ,
                    // ops ) ; to += ops ; for ( int scan = 1 ; scan < size ;
                    // scan ++ ) { String & entries = sitems [ scan ] ; memcpy (
                    // to , total_len , lenDelim ) ; to += lenDelim ; int
                    // lenItem = entries . size ( ) ; memcpy ( to , entries .
                    // data ( ) , lenItem ) ; to += lenItem ; } assert ( to -
                    // buffer == argc ) ; s . setSize ( argc ) ; return s ; }