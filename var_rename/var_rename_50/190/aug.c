static const char *parse_string(cJSON *pb, const char *str, const char **ep) {
  const char *pat = str + 1, *end_ptr = str + 1;
  char *dummy;
  char *out;
  int off = 0;
  unsigned uc, success;
  if (*str != '\"') {
    *ep = str;
    return 0;
  } /* not a string! */
  while (*end_ptr != '\"' && *end_ptr && ++off)
    if (*end_ptr++ == '\\')
      end_ptr++; /* Skip escaped quotes. */
  out = (char *)cJSON_malloc(
      off + 1); /* This is how long we need for the string, roughly. */
  if (!out)
    return 0;
  pb->valuestring =
      out; /* assign here so out will be deleted during cJSON_Delete() later */
  pb->type = cJSON_String;
  pat = str + 1;
  dummy = out;
  while (pat < end_ptr) {
    if (*pat != '\\')
      *dummy++ = *pat++;
    else {
      pat++;
      switch (*pat) {
      case 'b':
        *dummy++ = '\b';
        break;
      case 'f':
        *dummy++ = '\f';
        break;
      case 'n':
        *dummy++ = '\n';
        break;
      case 'r':
        *dummy++ = '\r';
        break;
      case 't':
        *dummy++ = '\t';
        break;
      case 'u': /* transcode utf16 to utf8. */
        uc = parse_hex4(pat + 1);
        pat += 4; /* get the unicode char. */
        if (pat >= end_ptr) {
          *ep = str;
          return 0;
        } /* invalid */
        if ((uc >= 0xDC00 && uc <= 0xDFFF) || uc == 0) {
          *ep = str;
          return 0;
        } /* check for invalid.   */
        if (uc >= 0xD800 && uc <= 0xDBFF) /* UTF16 surrogate pairs.	*/ {
          if (pat + 6 > end_ptr) {
            *ep = str;
            return 0;
          } /* invalid */
          if (pat[1] != '\\' || pat[2] != 'u') {
            *ep = str;
            return 0;
          } /* missing second-half of surrogate.    */
          success = parse_hex4(pat + 3);
          pat += 6;
          if (success < 0xDC00 || success > 0xDFFF) {
            *ep = str;
            return 0;
          } /* invalid second-half of surrogate.    */
          uc = 0x10000 + (((uc & 0x3FF) << 10) | (success & 0x3FF));
        }
        off = 4;
        if (uc < 0x80)
          off = 1;
        else if (uc < 0x800)
          off = 2;
        else if (uc < 0x10000)
          off = 3;
        dummy += off;
        switch (off) {
        case 4:
          *--dummy = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 3:
          *--dummy = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 2:
          *--dummy = ((uc | 0x80) & 0xBF);
          uc >>= 6;
        case 1:
          *--dummy = (uc | firstByteMark[off]);
        }
        dummy += off;
        break;
      default:
        *dummy++ = *pat;
        break;
      }
      pat++;
    }
  }
  *dummy = 0;
  if (*pat == '\"')
    pat++;
  return pat;
}