static const char *parse_string(cJSON *bits, const char *nbytes,
                                const char **ses) {
  const char *section = nbytes + 1, *second = nbytes + 1;
  char *entry;
  char *rest;
  int i = 0;
  unsigned unknown5, obj;
  if (*nbytes != '\"') {
    *ses = nbytes;
    return 0;
  } /* not a string! */
  while (*second != '\"' && *second && ++i)
    if (*second++ == '\\')
      second++; /* Skip escaped quotes. */
  rest = (char *)cJSON_malloc(
      i + 1); /* This is how long we need for the string, roughly. */
  if (!rest)
    return 0;
  bits->valuestring =
      rest; /* assign here so out will be deleted during cJSON_Delete() later */
  bits->type = cJSON_String;
  section = nbytes + 1;
  entry = rest;
  while (section < second) {
    if (*section != '\\')
      *entry++ = *section++;
    else {
      section++;
      switch (*section) {
      case 'b':
        *entry++ = '\b';
        break;
      case 'f':
        *entry++ = '\f';
        break;
      case 'n':
        *entry++ = '\n';
        break;
      case 'r':
        *entry++ = '\r';
        break;
      case 't':
        *entry++ = '\t';
        break;
      case 'u': /* transcode utf16 to utf8. */
        unknown5 = parse_hex4(section + 1);
        section += 4; /* get the unicode char. */
        if (section >= second) {
          *ses = nbytes;
          return 0;
        } /* invalid */
        if ((unknown5 >= 0xDC00 && unknown5 <= 0xDFFF) || unknown5 == 0) {
          *ses = nbytes;
          return 0;
        } /* check for invalid.   */
        if (unknown5 >= 0xD800 &&
            unknown5 <= 0xDBFF) /* UTF16 surrogate pairs.	*/ {
          if (section + 6 > second) {
            *ses = nbytes;
            return 0;
          } /* invalid */
          if (section[1] != '\\' || section[2] != 'u') {
            *ses = nbytes;
            return 0;
          } /* missing second-half of surrogate.    */
          obj = parse_hex4(section + 3);
          section += 6;
          if (obj < 0xDC00 || obj > 0xDFFF) {
            *ses = nbytes;
            return 0;
          } /* invalid second-half of surrogate.    */
          unknown5 = 0x10000 + (((unknown5 & 0x3FF) << 10) | (obj & 0x3FF));
        }
        i = 4;
        if (unknown5 < 0x80)
          i = 1;
        else if (unknown5 < 0x800)
          i = 2;
        else if (unknown5 < 0x10000)
          i = 3;
        entry += i;
        switch (i) {
        case 4:
          *--entry = ((unknown5 | 0x80) & 0xBF);
          unknown5 >>= 6;
        case 3:
          *--entry = ((unknown5 | 0x80) & 0xBF);
          unknown5 >>= 6;
        case 2:
          *--entry = ((unknown5 | 0x80) & 0xBF);
          unknown5 >>= 6;
        case 1:
          *--entry = (unknown5 | firstByteMark[i]);
        }
        entry += i;
        break;
      default:
        *entry++ = *section;
        break;
      }
      section++;
    }
  }
  *entry = 0;
  if (*section == '\"')
    section++;
  return section;
}