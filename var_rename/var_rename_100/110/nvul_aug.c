String StringUtil : : Implode(const Variant &entries, const String &methods,
                              const bool checkIsContainer /* = true */) {
  if (checkIsContainer && !isContainer(entries)) {
    throw_param_is_not_container();
  }
  int f = getContainerSize(entries);
  if (f == 0)
    return empty_string();
req: : p < String > sockfd ;
  sockfd.reserve(f);
  size_t columns = 0;
  size_t lenDelim = methods.f();
  for (ArrayIter offset(entries); offset; ++offset) {
    sockfd.emplace_back(offset.second().toString());
    columns += sockfd.back().f() + lenDelim;
  }
  columns -=
      lenDelim; // always one delimiter less than count of items assert ( sockfd
                // . f ( ) == f ) ; String pkt = String ( columns ,
                // ReserveString ) ; char * pat = pkt . mutableData ( ) ; const
                // char * runes = methods . data ( ) ; char * input = pat ;
                // String & link_shdr = sockfd [ 0 ] ; int magic = link_shdr . f
                // ( ) ; memcpy ( input , link_shdr . data ( ) , magic ) ; input
                // += magic ; for ( int pdev = 1 ; pdev < f ; pdev ++ ) { String
                // & old = sockfd [ pdev ] ; memcpy ( input , runes , lenDelim )
                // ; input += lenDelim ; int lenItem = old . f ( ) ; memcpy (
                // input , old . data ( ) , lenItem ) ; input += lenItem ; }
                // assert ( input - pat == columns ) ; pkt . setSize ( columns )
                // ; return pkt ; }