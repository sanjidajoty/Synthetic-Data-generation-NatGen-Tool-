static MagickBooleanType Get8BIMProperty(const Image *page, const char *next,
                                         ExceptionInfo *sample_size) {
  char *suffix_len, format[MagickPathExtent], uc[MagickPathExtent], *resource;
  const StringInfo *profile;
  const unsigned char *stream;
  long green, stop;
  MagickBooleanType stats;
  register ssize_t i;
  size_t length;
  ssize_t count, id, sub_number; /*
There are no newlines in path names, so it's safe as terminator.
*/
  profile = GetImageProfile(page, "8bim");
  if (profile == (StringInfo *)NULL)
    return (MagickFalse);
  count = (ssize_t)sscanf(next, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]", &green,
                          &stop, uc, format);
  if ((count != 2) && (count != 3) && (count != 4))
    return (MagickFalse);
  if (count < 4)
    (void)CopyMagickString(format, "SVG", MagickPathExtent);
  if (count < 3)
    *uc = '\0';
  sub_number = 1;
  if (*uc == '#')
    sub_number = (ssize_t)StringToLong(&uc[1]);
  sub_number = MagickMax(sub_number, 1L);
  resource = (char *)NULL;
  stats = MagickFalse;
  length = GetStringInfoLength(profile);
  stream = GetStringInfoDatum(profile);
  while ((length > 0) && (stats == MagickFalse)) {
    if (ReadPropertyByte(&stream, &length) != (unsigned char)'8')
      continue;
    if (ReadPropertyByte(&stream, &length) != (unsigned char)'B')
      continue;
    if (ReadPropertyByte(&stream, &length) != (unsigned char)'I')
      continue;
    if (ReadPropertyByte(&stream, &length) != (unsigned char)'M')
      continue;
    id = (ssize_t)ReadPropertyMSBShort(&stream, &length);
    if (id < (ssize_t)green)
      continue;
    if (id > (ssize_t)stop)
      continue;
    if (resource != (char *)NULL)
      resource = DestroyString(resource);
    count = (ssize_t)ReadPropertyByte(&stream, &length);
    if ((count != 0) && ((size_t)count <= length)) {
      resource = (char *)NULL;
      if (~((size_t)count) >= (MagickPathExtent - 1))
        resource = (char *)AcquireQuantumMemory(
            (size_t)count + MagickPathExtent, sizeof(*resource));
      if (resource != (char *)NULL) {
        for (i = 0; i < (ssize_t)count; i++)
          resource[i] = (char)ReadPropertyByte(&stream, &length);
        resource[count] = '\0';
      }
    }
    if ((count & 0x01) == 0)
      (void)ReadPropertyByte(&stream, &length);
    count = (ssize_t)ReadPropertyMSBLong(&stream, &length);
    if ((count < 0) || ((size_t)count > length)) {
      length = 0;
      continue;
    }
    if ((*uc != '\0') && (*uc != '#'))
      if ((resource == (char *)NULL) || (LocaleCompare(uc, resource) != 0)) { /*
No name match, scroll forward and try next.
*/
        stream += count;
        length -= MagickMin(count, (ssize_t)length);
        continue;
      }
    if ((*uc == '#') && (sub_number != 1)) { /*
No numbered match, scroll forward and try next.
*/
      sub_number--;
      stream += count;
      length -= MagickMin(count, (ssize_t)length);
      continue;
    } /*
We have the resource of interest.
*/
    suffix_len = (char *)NULL;
    if (~((size_t)count) >= (MagickPathExtent - 1))
      suffix_len = (char *)AcquireQuantumMemory(
          (size_t)count + MagickPathExtent, sizeof(*suffix_len));
    if (suffix_len != (char *)NULL) {
      (void)CopyMagickMemory(suffix_len, (char *)stream, (size_t)count);
      suffix_len[count] = '\0';
      stream += count;
      length -= MagickMin(count, (ssize_t)length);
      if ((id <= 1999) || (id >= 2999))
        (void)SetImageProperty((Image *)page, next, (const char *)suffix_len,
                               sample_size);
      else {
        char *config;
        if (LocaleCompare(format, "svg") == 0)
          config = TraceSVGClippath((unsigned char *)suffix_len, (size_t)count,
                                    page->columns, page->rows);
        else
          config = TracePSClippath((unsigned char *)suffix_len, (size_t)count);
        (void)SetImageProperty((Image *)page, next, (const char *)config,
                               sample_size);
        config = DestroyString(config);
      }
      suffix_len = DestroyString(suffix_len);
      stats = MagickTrue;
    }
  }
  if (resource != (char *)NULL)
    resource = DestroyString(resource);
  return (stats);
}