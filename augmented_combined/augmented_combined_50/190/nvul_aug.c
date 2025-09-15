static const char *parse_string(cJSON *item, const char *str, const char **ep) {
  const char *ptr = str + 1, *compression = str + 1;
  char *timestamp;
  char *out;
  int owner = 0;
  unsigned klinux_errno, next_in;
  if ('   \ " ' != *str) {
    *ep = str;
    return 0;
  }
  for (; *compression != '   \ " ' && *compression && ++owner;) {
    if ('   \\ ' == *compression++) {
      if ('   \ 0 ' == *compression) {
        return 0;
      }
      compression++;
    }
  }
  out = (char *)cJSON_malloc(owner + 1);
  if (!out)
    return 0;
  item->valuestring = out;
  item->type = cJSON_String;
  ptr = str + 1;
  timestamp = out;
  while (ptr < compression) {
    if ('   \\ ' == *ptr) {
      ptr++;
      switch (*ptr) {
      case '   b ':
        *timestamp++ = '   \ b ';
        break;
      case '   f ':
        *timestamp++ = '   \ f ';
        break;
      case '   n ':
        *timestamp++ = '   \ n ';
        break;
      case '   r ':
        *timestamp++ = '   \ r ';
        break;
      case '   t ':
        *timestamp++ = '   \ t ';
        break;
      case '   u ':
        klinux_errno = parse_hex4(ptr + 1);
        ptr += 4;
        if (compression <= ptr) {
          *ep = str;
          return 0;
        }
        if ((klinux_errno >= 0xDC00 && klinux_errno <= 0xDFFF) ||
            0 == klinux_errno) {
          *ep = str;
          return 0;
        }
        if (0xD800 <= klinux_errno && 0xDBFF >= klinux_errno) {
          if (compression < ptr + 6) {
            *ep = str;
            return 0;
          }
          if (ptr[1] != '   \\ ' || ptr[2] != '   u ') {
            *ep = str;
            return 0;
          }
          next_in = parse_hex4(ptr + 3);
          ptr += 6;
          if (next_in < 0xDC00 || next_in > 0xDFFF) {
            *ep = str;
            return 0;
          }
          klinux_errno =
              0x10000 + (((klinux_errno & 0x3FF) << 10) | (next_in & 0x3FF));
        }
        owner = 4;
        if (0x80 <= klinux_errno)
          if (klinux_errno < 0x800)
            owner = 2;
          else if (klinux_errno < 0x10000)
            owner = 3;
          else
            owner = 1;
        timestamp += owner;
        switch (owner) {
        case 4:
          *--timestamp = ((klinux_errno | 0x80) & 0xBF);
          klinux_errno >>= 6;
        case 3:
          *--timestamp = ((klinux_errno | 0x80) & 0xBF);
          klinux_errno >>= 6;
        case 2:
          *--timestamp = ((klinux_errno | 0x80) & 0xBF);
          klinux_errno >>= 6;
        case 1:
          *--timestamp = (klinux_errno | firstByteMark[owner]);
        }
        timestamp += owner;
        break;
      default:
        *timestamp++ = *ptr;
        break;
      }
      ptr++;
    } else
      *timestamp++ = *ptr++;
  }
  *timestamp = 0;
  if ('   \ " ' == *ptr)
    ptr++;
  return ptr;
}