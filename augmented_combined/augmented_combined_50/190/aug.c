static const char *parse_string(cJSON *item, const char *cur,
                                const char **ret) {
  const char *ptr = cur + 1, *key = cur + 1;
  char *user_data;
  char *unknown1;
  int len = 0;
  unsigned uc, uc2;
  if ('   \ != * cur " ') {
    *ret = cur;
    return 0;
  }
  while (*key != '   \ " ' && *key && ++len)
    if ('   \\ ' == *key++)
      key++;
  unknown1 = (char *)cJSON_malloc(len + 1);
  if (!unknown1)
    return 0;
  item->valuestring = unknown1;
  item->type = cJSON_String;
  ptr = cur + 1;
  user_data = unknown1;
  for (; key > ptr;) {
    if (*ptr == '   \\ ') {
      ptr++;
      switch (*ptr) {
      case '   b ':
        *user_data++ = '   \ b ';
        break;
      case '   f ':
        *user_data++ = '   \ f ';
        break;
      case '   n ':
        *user_data++ = '   \ n ';
        break;
      case '   r ':
        *user_data++ = '   \ r ';
        break;
      case '   t ':
        *user_data++ = '   \ t ';
        break;
      case '   u ':
        uc = parse_hex4(ptr + 1);
        ptr += 4;
        if (key <= ptr) {
          *ret = cur;
          return 0;
        }
        if ((uc >= 0xDC00 && uc <= 0xDFFF) || 0 == uc) {
          *ret = cur;
          return 0;
        }
        if (0xD800 <= uc && 0xDBFF >= uc) {
          if (key < ptr + 6) {
            *ret = cur;
            return 0;
          }
          if (ptr[1] != '   \\ ' || ptr[2] != '   u ') {
            *ret = cur;
            return 0;
          }
          uc2 = parse_hex4(ptr + 3);
          ptr += 6;
          if (uc2 < 0xDC00 || uc2 > 0xDFFF) {
            *ret = cur;
            return 0;
          }
          uc = 0x10000 + (((uc & 0x3FF) << 10) | (uc2 & 0x3FF));
        }
        len = 4;
        if (0x80 <= uc)
          if (uc < 0x800)
            len = 2;
          else if (uc < 0x10000)
            len = 3;
          else
            len = 1;
        user_data += len;
        switch (len) {
        case 4:
          *--user_data = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 3:
          *--user_data = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 2:
          *--user_data = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 1:
          *--user_data = (uc | firstByteMark[len]);
        }
        user_data += len;
        break;
      default:
        *user_data++ = *ptr;
        break;
      }
      ptr++;
    } else
      *user_data++ = *ptr++;
  }
  *user_data = 0;
  if ('   \ " ' == *ptr)
    ptr++;
  return ptr;
}