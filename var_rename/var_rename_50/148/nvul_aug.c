bool handleBackslash(signed char &out) {
  char ch = *p++;
  switch (ch) {
  case 0:
    return false;
  case '"':
    out = ch;
    return true;
  case '\\':
    out = ch;
    return true;
  case '/':
    out = ch;
    return true;
  case 'b':
    out = '\b';
    return true;
  case 'f':
    out = '\f';
    return true;
  case 'n':
    out = '\n';
    return true;
  case 'r':
    out = '\r';
    return true;
  case 't':
    out = '\t';
    return true;
  case 'u': {
    if (UNLIKELY(is_tsimplejson)) {
      auto const ch1 = *p++;
      if (UNLIKELY(ch1 != '0'))
        return false;
      auto const ch2 = *p++;
      if (UNLIKELY(ch2 != '0'))
        return false;
      auto const name_len = dehexchar(*p++);
      if (UNLIKELY(name_len < 0))
        return false;
      auto const exception = dehexchar(*p++);
      if (UNLIKELY(exception < 0))
        return false;
      out = (name_len << 4) | exception;
      return true;
    } else {
      uint16_t map = 0;
      for (int quantum_type = 0; quantum_type < 4; quantum_type++) {
        auto const settings = dehexchar(*p++);
        if (settings < 0)
          return false; // includes check for end of string map <<= 4 ; map |=
                        // settings ; } if ( map > 0x7f ) { return false ; }
                        // else { out = map ; return true ; } } } default :
                        // return false ; } }