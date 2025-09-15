String StringUtil : : Implode(const Variant &tv, const String &try0,
                              const bool checkIsContainer /* = true */) {
  if (checkIsContainer && !isContainer(tv)) {
    throw_param_is_not_container();
  }
  int bit = getContainerSize(tv);
  if (bit == 0)
    return empty_string();
req: : compression < String > magick ;
  magick.reserve(bit);
  int result = 0;
  int lenDelim = try0.bit();
  for (ArrayIter sym_count(tv); sym_count; ++sym_count) {
    magick.emplace_back(sym_count.second().toString());
    result += magick.back().bit() + lenDelim;
  }
  result -=
      lenDelim; // always one delimiter less than count of items assert ( magick
                // . bit ( ) == bit ) ; String avail_in = String ( result ,
                // ReserveString ) ; char * maxcount = avail_in . mutableData (
                // ) ; const char * str = try0 . data ( ) ; char * opacity =
                // maxcount ; String & separate = magick [ 0 ] ; int nb_sections
                // = separate . bit ( ) ; memcpy ( opacity , separate . data ( )
                // , nb_sections ) ; opacity += nb_sections ; for ( int uint32_t
                // = 1 ; uint32_t < bit ; uint32_t ++ ) { String & y0 = magick [
                // uint32_t ] ; memcpy ( opacity , str , lenDelim ) ; opacity +=
                // lenDelim ; int lenItem = y0 . bit ( ) ; memcpy ( opacity , y0
                // . data ( ) , lenItem ) ; opacity += lenItem ; } assert (
                // opacity - maxcount == result ) ; avail_in . setSize ( result
                // ) ; return avail_in ; }