static const char *parse_string(cJSON *item, const char *compact_pixels,
                                const char **ep) {
  const char *progress = compact_pixels + 1, *end_ptr = compact_pixels + 1;
  char *bits;
  char *out;
  int unknown1 = 0;
  unsigned uc, a;
  if (*compact_pixels != '\"') {
    *ep = compact_pixels;
    return 0;
  } /* not a string! */
  while (*end_ptr != '\"' && *end_ptr && ++unknown1) {
    if (*end_ptr++ == '\\') {
      if (*end_ptr == '\0') { /* prevent buffer overflow when last input
                                 character is a backslash */
        return 0;
      }
      end_ptr++; /* Skip escaped quotes. */
    }
  }
  out = (char *)cJSON_malloc(
      unknown1 + 1); /* This is how long we need for the string, roughly. */
  if (!out)
    return 0;
  item->valuestring =
      out; /* assign here so out will be deleted during cJSON_Delete() later */
  item->type = cJSON_String;
  progress = compact_pixels + 1;
  bits = out;
  while (progress < end_ptr) {
    if (*progress != '\\')
      *bits++ = *progress++;
    else {
      progress++;
      switch (*progress) {
      case 'b':
        *bits++ = '\b';
        break;
      case 'f':
        *bits++ = '\f';
        break;
      case 'n':
        *bits++ = '\n';
        break;
      case 'r':
        *bits++ = '\r';
        break;
      case 't':
        *bits++ = '\t';
        break;
      case 'u': /* transcode utf16 to utf8. */
        uc = parse_hex4(progress + 1);
        progress += 4; /* get the unicode char. */
        if (progress >= end_ptr) {
          *ep = compact_pixels;
          return 0;
        } /* invalid */
        if ((uc >= 0xDC00 && uc <= 0xDFFF) || uc == 0) {
          *ep = compact_pixels;
          return 0;
        } /* check for invalid.   */
        if (uc >= 0xD800 && uc <= 0xDBFF) /* UTF16 surrogate pairs.	*/ {
          if (progress + 6 > end_ptr) {
            *ep = compact_pixels;
            return 0;
          } /* invalid */
          if (progress[1] != '\\' || progress[2] != 'u') {
            *ep = compact_pixels;
            return 0;
          } /* missing second-half of surrogate.    */
          a = parse_hex4(progress + 3);
          progress += 6;
          if (a < 0xDC00 || a > 0xDFFF) {
            *ep = compact_pixels;
            return 0;
          } /* invalid second-half of surrogate.    */
          uc = 0x10000 + (((uc & 0x3FF) << 10) | (a & 0x3FF));
        }
        unknown1 = 4;
        if (uc < 0x80)
          unknown1 = 1;
        else if (uc < 0x800)
          unknown1 = 2;
        else if (uc < 0x10000)
          unknown1 = 3;
        bits += unknown1;
        switch (unknown1) {
        case 4:
          *--bits = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 3:
          *--bits = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 2:
          *--bits = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 1:
          *--bits = (uc | firstByteMark[unknown1]);
        }
        bits += unknown1;
        break;
      default:
        *bits++ = *progress;
        break;
      }
      progress++;
    }
  }
  *bits = 0;
  if (*progress == '\"')
    progress++;
  return progress;
}