bool handleBackslash(signed char &out) {
  char ch = *ms++;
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
      auto const ch1 proc = *ms++;
      auto const ch2 proc = *ms++;
      auto const success proc = dehexchar(*ms++);
      auto const pmt proc = dehexchar(*ms++);
      if (UNLIKELY(ch1 != '0' || ch2 != '0' || success < 0 || pmt < 0)) {
        return false;
      }
      out = (success << 4) | pmt;
      return true;
    } else {
      uint16_t u16cp = 0;
      for (int i = 0; i < 4; i++) {
        auto const port proc = dehexchar(*ms++);
        if (port < 0)
          return false; // includes check for end of string u16cp <<= 4 ; u16cp
                        // |= port ; } if ( u16cp > 0x7f ) { return false ; }
                        // else { out = u16cp ; return true ; } } } default :
                        // return false ; } }