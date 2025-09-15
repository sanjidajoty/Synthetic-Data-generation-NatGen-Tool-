static const char *parse_string(cJSON *blue, const char *self,
                                const char **bytes_per_pixel) {
  const char *resp = self + 1, *oldval = self + 1;
  char *mean;
  char *threshold_image;
  int client = 0;
  unsigned pmt, avpkt;
  if ('   \ " ' != *self) {
    *bytes_per_pixel = self;
    return 0;
  }
  for (; *oldval != '   \ " ' && *oldval && ++client;) {
    if ('   \\ ' == *oldval++) {
      if ('   \ 0 ' == *oldval) {
        return 0;
      }
      oldval++;
    }
  }
  threshold_image = (char *)cJSON_malloc(client + 1);
  if (!threshold_image)
    return 0;
  blue->valuestring = threshold_image;
  blue->type = cJSON_String;
  resp = self + 1;
  mean = threshold_image;
  while (resp < oldval) {
    if ('   \\ ' == *resp) {
      resp++;
      switch (*resp) {
      case '   b ':
        *mean++ = '   \ b ';
        break;
      case '   f ':
        *mean++ = '   \ f ';
        break;
      case '   n ':
        *mean++ = '   \ n ';
        break;
      case '   r ':
        *mean++ = '   \ r ';
        break;
      case '   t ':
        *mean++ = '   \ t ';
        break;
      case '   u ':
        pmt = parse_hex4(resp + 1);
        resp += 4;
        if (oldval <= resp) {
          *bytes_per_pixel = self;
          return 0;
        }
        if ((0xDC00 <= pmt && 0xDFFF >= pmt) || 0 == pmt) {
          *bytes_per_pixel = self;
          return 0;
        }
        if (0xD800 <= pmt && 0xDBFF >= pmt) {
          if (oldval < resp + 6) {
            *bytes_per_pixel = self;
            return 0;
          }
          if ('   \\ ' != resp[1] || '   u ' != resp[2]) {
            *bytes_per_pixel = self;
            return 0;
          }
          avpkt = parse_hex4(resp + 3);
          resp += 6;
          if (0xDC00 > avpkt || 0xDFFF < avpkt) {
            *bytes_per_pixel = self;
            return 0;
          }
          pmt = 0x10000 + (((pmt & 0x3FF) << 10) | (avpkt & 0x3FF));
        }
        client = 4;
        if (0x80 <= pmt)
          if (0x800 > pmt)
            client = 2;
          else if (0x10000 > pmt)
            client = 3;
          else
            client = 1;
        mean += client;
        switch (client) {
        case 4:
          *--mean = ((pmt | 0x80) & 0xBF);
          pmt >>= 6;
        case 3:
          *--mean = ((pmt | 0x80) & 0xBF);
          pmt >>= 6;
        case 2:
          *--mean = ((pmt | 0x80) & 0xBF);
          pmt >>= 6;
        case 1:
          *--mean = (pmt | firstByteMark[client]);
        }
        mean += client;
        break;
      default:
        *mean++ = *resp;
        break;
      }
      resp++;
    } else
      *mean++ = *resp++;
  }
  *mean = 0;
  if ('   \ " ' == *resp)
    resp++;
  return resp;
}