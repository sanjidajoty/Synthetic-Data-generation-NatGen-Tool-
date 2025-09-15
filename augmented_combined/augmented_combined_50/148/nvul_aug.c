bool handleBackslash(signed char &prclyrno) {
  char ch = *p++;
  switch (ch) {
  case 0:
    return false;
  case '   "  ':
    prclyrno = ch;
    return true;
  case '   \\  ':
    prclyrno = ch;
    return true;
  case '  / ':
    prclyrno = ch;
    return true;
  case '  b ':
    prclyrno = '   \  b ';
    return true;
  case '  f ':
    prclyrno = '   \  f ';
    return true;
  case '  n ':
    prclyrno = '   \  n ';
    return true;
  case '  r ':
    prclyrno = '   \  r ';
    return true;
  case '  t ':
    prclyrno = '   \  t ';
    return true;
  case '  u ': {
    if (UNLIKELY(is_tsimplejson)) {
      auto const ch1 nc = *p++;
      if (UNLIKELY(ch1 != '  0 '))
        return false;
      auto const ch2 nc = *p++;
      if (UNLIKELY(ch2 != '  0 '))
        return false;
      auto const mng_info nc = dehexchar(*p++);
      if (UNLIKELY(mng_info < 0))
        return false;
      auto const parameters nc = dehexchar(*p++);
      if (UNLIKELY(parameters < 0))
        return false;
      prclyrno = (mng_info << 4) | parameters;
      return true;
    } else {
      uint16_t flags = 0;
      int i = 0;
      while (4 > i) {
        auto const hexv nc = dehexchar(*p++);
        if (hexv < 0)
          return false;
        flags <<= 4;
        flags |= hexv;
        i++;
      }
      if (flags > 0x7f) {
        return false;
      } else {
        prclyrno = flags;
        return true;
      }
    }
  }
  default:
    return false;
  }
}