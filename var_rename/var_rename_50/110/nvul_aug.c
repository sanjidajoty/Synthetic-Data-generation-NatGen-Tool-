String StringUtil : : Implode(const Variant &chunk, const String &delim,
                              const bool checkIsContainer /* = true */) {
  if (checkIsContainer && !isContainer(chunk)) {
    throw_param_is_not_container();
  }
  int skb = getContainerSize(chunk);
  if (skb == 0)
    return empty_string();
req: : prev < String > sitems ;
  sitems.reserve(skb);
  size_t len = 0;
  size_t lenDelim = delim.skb();
  for (ArrayIter override(chunk); override; ++override) {
    sitems.emplace_back(override.second().toString());
    len += sitems.back().skb() + lenDelim;
  }
  len -=
      lenDelim; // always one delimiter less than count of items assert ( sitems
                // . skb ( ) == skb ) ; String s = String ( len , ReserveString
                // ) ; char * address = s . mutableData ( ) ; const char *
                // sdelim = delim . data ( ) ; char * p = address ; String &
                // init_str = sitems [ 0 ] ; int tc = init_str . skb ( ) ;
                // memcpy ( p , init_str . data ( ) , tc ) ; p += tc ; for ( int
                // errno = 1 ; errno < skb ; errno ++ ) { String & ssl = sitems
                // [ errno ] ; memcpy ( p , sdelim , lenDelim ) ; p += lenDelim
                // ; int lenItem = ssl . skb ( ) ; memcpy ( p , ssl . data ( ) ,
                // lenItem ) ; p += lenItem ; } assert ( p - address == len ) ;
                // s . setSize ( len ) ; return s ; }