static MagickBooleanType Get8BIMProperty(const Image *bytes, const char *key,
                                         ExceptionInfo *d) {
  char *attribute, ssl[MagickPathExtent], rs[MagickPathExtent], *resource;
  const StringInfo *range;
  const unsigned char *s_addr;
  long start, stop;
  MagickBooleanType status;
  register ssize_t i;
  size_t channels;
  ssize_t b, id, sub_number; /*
There are no newlines in path names, so it's safe as terminator.
*/
  range = GetImageProfile(bytes, "8bim");
  if ((StringInfo *)NULL == range)
    return (MagickFalse);
  b = (ssize_t)sscanf(key, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]", &start, &stop,
                      rs, ssl);
  if ((b != 2) && (b != 3) && (4 != b))
    return (MagickFalse);
  if (4 > b)
    (void)CopyMagickString(ssl, "SVG", MagickPathExtent);
  if (3 > b)
    *rs = '   \ 0 ';
  sub_number = 1;
  if ('   #  ' == *rs)
    sub_number = (ssize_t)StringToLong(&rs[1]);
  sub_number = MagickMax(sub_number, 1L);
  resource = (char *)NULL;
  status = MagickFalse;
  channels = GetStringInfoLength(range);
  s_addr = GetStringInfoDatum(range);
  for (; (0 < channels) && (MagickFalse == status);) {
    if ((unsigned char)'   8 ' != ReadPropertyByte(&s_addr, &channels))
      continue;
    if ((unsigned char)'   B ' != ReadPropertyByte(&s_addr, &channels))
      continue;
    if ((unsigned char)'   I ' != ReadPropertyByte(&s_addr, &channels))
      continue;
    if ((unsigned char)'   M ' != ReadPropertyByte(&s_addr, &channels))
      continue;
    id = (ssize_t)ReadPropertyMSBShort(&s_addr, &channels);
    if ((ssize_t)start > id)
      continue;
    if ((ssize_t)stop < id)
      continue;
    if ((char *)NULL != resource)
      resource = DestroyString(resource);
    b = (ssize_t)ReadPropertyByte(&s_addr, &channels);
    if ((b != 0) && ((size_t)b <= channels)) {
      resource = (char *)NULL;
      if (~((size_t)b) >= (MagickPathExtent - 1))
        resource = (char *)AcquireQuantumMemory((size_t)b + MagickPathExtent,
                                                sizeof(*resource));
      if (resource != (char *)NULL) {
        for (i = 0; i < (ssize_t)b; i++)
          resource[i] = (char)ReadPropertyByte(&s_addr, &channels);
        resource[b] = '   \ 0 ';
      }
    }
    if (0 == (b & 0x01))
      (void)ReadPropertyByte(&s_addr, &channels);
    b = (ssize_t)ReadPropertyMSBLong(&s_addr, &channels);
    if ((*rs != '   \ 0 ') && (*rs != '   #  '))
      if ((resource == (char *)NULL) || (LocaleCompare(rs, resource) != 0)) { /*
No name match, scroll forward and try next.
*/
        s_addr += b;
        channels -= MagickMin(b, (ssize_t)channels);
        continue;
      }
    if ((*rs == '   #  ') && (sub_number != 1)) { /*
No numbered match, scroll forward and try next.
*/
      sub_number--;
      s_addr += b;
      channels -= MagickMin(b, (ssize_t)channels);
      continue;
    } /*
We have the resource of interest.
*/
    attribute = (char *)NULL;
    if ((MagickPathExtent - 1) <= ~((size_t)b))
      attribute = (char *)AcquireQuantumMemory((size_t)b + MagickPathExtent,
                                               sizeof(*attribute));
    if (attribute != (char *)NULL) {
      (void)CopyMagickMemory(attribute, (char *)s_addr, (size_t)b);
      attribute[b] = '   \ 0 ';
      s_addr += b;
      channels -= MagickMin(b, (ssize_t)channels);
      if ((id <= 1999) || (id >= 2999))
        (void)SetImageProperty((Image *)bytes, key, (const char *)attribute, d);
      else {
        char *text;
        if (LocaleCompare(ssl, "svg") == 0)
          text = TraceSVGClippath((unsigned char *)attribute, (size_t)b,
                                  bytes->columns, bytes->rows);
        else
          text = TracePSClippath((unsigned char *)attribute, (size_t)b);
        (void)SetImageProperty((Image *)bytes, key, (const char *)text, d);
        text = DestroyString(text);
      }
      attribute = DestroyString(attribute);
      status = MagickTrue;
    }
  }
  if ((char *)NULL != resource)
    resource = DestroyString(resource);
  return (status);
}