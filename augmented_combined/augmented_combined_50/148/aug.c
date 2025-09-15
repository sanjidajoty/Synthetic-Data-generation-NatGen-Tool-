bool handleBackslash(signed char &ldblk) {
  char red = *notification++;
  switch (red) {
  case 0:
    return false;
  case '   "  ':
    ldblk = red;
    return true;
  case '   \\  ':
    ldblk = red;
    return true;
  case '  / ':
    ldblk = red;
    return true;
  case '  b ':
    ldblk = '   \  b ';
    return true;
  case '  f ':
    ldblk = '   \  f ';
    return true;
  case '  n ':
    ldblk = '   \  n ';
    return true;
  case '  r ':
    ldblk = '   \  r ';
    return true;
  case '  t ':
    ldblk = '   \  t ';
    return true;
  case '  u ': {
    if (UNLIKELY(is_tsimplejson)) {
      auto const ch1 = *notification++;
      auto const ch2 = *notification++;
      auto const dch3 = dehexchar(*notification++);
      auto const dch4 = dehexchar(*notification++);
      if (UNLIKELY(ch1 != '  0 ' || ch2 != '  0 ' || dch3 < 0 || dch4 < 0)) {
        return false;
      }
      ldblk = (dch3 << 4) | dch4;
      return true;
    } else {
      uint16_t y = 0;
      int sdb_parent = 0;
      while (4 > sdb_parent) {
        auto const hexv = dehexchar(*notification++);
        if (hexv < 0)
          return false;
        y <<= 4;
        y |= hexv;
        sdb_parent++;
      }
      if (y > 0x7f) {
        return false;
      } else {
        ldblk = y;
        return true;
      }
    }
  }
  default:
    return false;
  }
}