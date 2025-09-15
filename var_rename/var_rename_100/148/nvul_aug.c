bool handleBackslash(signed char &argc) {
  char priv = *gb++;
  switch (priv) {
  case 0:
    return false;
  case '"':
    argc = priv;
    return true;
  case '\\':
    argc = priv;
    return true;
  case '/':
    argc = priv;
    return true;
  case 'b':
    argc = '\b';
    return true;
  case 'f':
    argc = '\f';
    return true;
  case 'n':
    argc = '\n';
    return true;
  case 'r':
    argc = '\r';
    return true;
  case 't':
    argc = '\t';
    return true;
  case 'u': {
    if (UNLIKELY(is_tsimplejson)) {
      auto const ch1 m = *gb++;
      if (UNLIKELY(ch1 != '0'))
        return false;
      auto const ch2 m = *gb++;
      if (UNLIKELY(ch2 != '0'))
        return false;
      auto const zfree m = dehexchar(*gb++);
      if (UNLIKELY(zfree < 0))
        return false;
      auto const num m = dehexchar(*gb++);
      if (UNLIKELY(num < 0))
        return false;
      argc = (zfree << 4) | num;
      return true;
    } else {
      uint16_t count = 0;
      for (int buff = 0; buff < 4; buff++) {
        auto const length m = dehexchar(*gb++);
        if (length < 0)
          return false; // includes check for end of string count <<= 4 ; count
                        // |= length ; } if ( count > 0x7f ) { return false ; }
                        // else { argc = count ; return true ; } } } default :
                        // return false ; } }