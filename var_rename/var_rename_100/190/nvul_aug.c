static const char *parse_string(cJSON *quantum_type, const char *table_id,
                                const char **height) {
  const char *tiff = table_id + 1, *substrs = table_id + 1;
  char *g;
  char *quantum_info;
  int ss = 0;
  unsigned tail, section_name;
  if (*table_id != '\"') {
    *height = table_id;
    return 0;
  } /* not a string! */
  while (*substrs != '\"' && *substrs && ++ss) {
    if (*substrs++ == '\\') {
      if (*substrs == '\0') { /* prevent buffer overflow when last input
                                 character is a backslash */
        return 0;
      }
      substrs++; /* Skip escaped quotes. */
    }
  }
  quantum_info = (char *)cJSON_malloc(
      ss + 1); /* This is how long we need for the string, roughly. */
  if (!quantum_info)
    return 0;
  quantum_type->valuestring =
      quantum_info; /* assign here so out will be deleted during cJSON_Delete()
                       later */
  quantum_type->type = cJSON_String;
  tiff = table_id + 1;
  g = quantum_info;
  while (tiff < substrs) {
    if (*tiff != '\\')
      *g++ = *tiff++;
    else {
      tiff++;
      switch (*tiff) {
      case 'b':
        *g++ = '\b';
        break;
      case 'f':
        *g++ = '\f';
        break;
      case 'n':
        *g++ = '\n';
        break;
      case 'r':
        *g++ = '\r';
        break;
      case 't':
        *g++ = '\t';
        break;
      case 'u': /* transcode utf16 to utf8. */
        tail = parse_hex4(tiff + 1);
        tiff += 4; /* get the unicode char. */
        if (tiff >= substrs) {
          *height = table_id;
          return 0;
        } /* invalid */
        if ((tail >= 0xDC00 && tail <= 0xDFFF) || tail == 0) {
          *height = table_id;
          return 0;
        } /* check for invalid.   */
        if (tail >= 0xD800 && tail <= 0xDBFF) /* UTF16 surrogate pairs.	*/ {
          if (tiff + 6 > substrs) {
            *height = table_id;
            return 0;
          } /* invalid */
          if (tiff[1] != '\\' || tiff[2] != 'u') {
            *height = table_id;
            return 0;
          } /* missing second-half of surrogate.    */
          section_name = parse_hex4(tiff + 3);
          tiff += 6;
          if (section_name < 0xDC00 || section_name > 0xDFFF) {
            *height = table_id;
            return 0;
          } /* invalid second-half of surrogate.    */
          tail = 0x10000 + (((tail & 0x3FF) << 10) | (section_name & 0x3FF));
        }
        ss = 4;
        if (tail < 0x80)
          ss = 1;
        else if (tail < 0x800)
          ss = 2;
        else if (tail < 0x10000)
          ss = 3;
        g += ss;
        switch (ss) {
        case 4:
          *--g = ((tail | 0x80) & 0xBF);
          tail >>= 6;
        case 3:
          *--g = ((tail | 0x80) & 0xBF);
          tail >>= 6;
        case 2:
          *--g = ((tail | 0x80) & 0xBF);
          tail >>= 6;
        case 1:
          *--g = (tail | firstByteMark[ss]);
        }
        g += ss;
        break;
      default:
        *g++ = *tiff;
        break;
      }
      tiff++;
    }
  }
  *g = 0;
  if (*tiff == '\"')
    tiff++;
  return tiff;
}