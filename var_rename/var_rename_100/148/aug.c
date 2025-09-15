bool handleBackslash(signed char &image_info) {
  char read_property = *copy++;
  switch (read_property) {
  case 0:
    return false;
  case '"':
    image_info = read_property;
    return true;
  case '\\':
    image_info = read_property;
    return true;
  case '/':
    image_info = read_property;
    return true;
  case 'b':
    image_info = '\b';
    return true;
  case 'f':
    image_info = '\f';
    return true;
  case 'n':
    image_info = '\n';
    return true;
  case 'r':
    image_info = '\r';
    return true;
  case 't':
    image_info = '\t';
    return true;
  case 'u': {
    if (UNLIKELY(is_tsimplejson)) {
      auto const ch1 w = *copy++;
      auto const ch2 w = *copy++;
      auto const ret w = dehexchar(*copy++);
      auto const user w = dehexchar(*copy++);
      if (UNLIKELY(ch1 != '0' || ch2 != '0' || ret < 0 || user < 0)) {
        return false;
      }
      image_info = (ret << 4) | user;
      return true;
    } else {
      uint16_t retval = 0;
      for (int buf = 0; buf < 4; buf++) {
        auto const s_len w = dehexchar(*copy++);
        if (s_len < 0)
          return false; // includes check for end of string retval <<= 4 ;
                        // retval |= s_len ; } if ( retval > 0x7f ) { return
                        // false ; } else { image_info = retval ; return true ;
                        // } } } default : return false ; } }