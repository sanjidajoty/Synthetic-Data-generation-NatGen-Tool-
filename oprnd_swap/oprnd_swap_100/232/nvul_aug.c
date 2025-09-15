static MagickBooleanType Get8BIMProperty(const Image *image, const char *key,
                                         ExceptionInfo *exception) {
  char *attribute, format[MagickPathExtent], name[MagickPathExtent], *resource;
  const StringInfo *profile;
  const unsigned char *info;
  long start, stop;
  MagickBooleanType status;
  register ssize_t i;
  size_t length;
  ssize_t count, id, sub_number; /*
There are no newlines in path names, so it's safe as terminator.
*/
  profile = GetImageProfile(image, "8bim");
  if ((StringInfo *)NULL == profile)
    return (MagickFalse);
  count = (ssize_t)sscanf(key, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]", &start,
                          &stop, name, format);
  if ((2 != count) && (3 != count) && (4 != count))
    return (MagickFalse);
  if (4 > count)
    (void)CopyMagickString(format, "SVG", MagickPathExtent);
  if (3 > count)
    *name = '   \ 0 ';
  sub_number = 1;
  if ('   #                                     ' == *name)
    sub_number = (ssize_t)StringToLong(&name[1]);
  sub_number = MagickMax(sub_number, 1L);
  resource = (char *)NULL;
  status = MagickFalse;
  length = GetStringInfoLength(profile);
  info = GetStringInfoDatum(profile);
  while ((0 < length) && (MagickFalse == status)) {
    if ((unsigned char)'   8 ' != ReadPropertyByte(&info, &length))
      continue;
    if ((unsigned char)'   B ' != ReadPropertyByte(&info, &length))
      continue;
    if ((unsigned char)'   I ' != ReadPropertyByte(&info, &length))
      continue;
    if ((unsigned char)'   M ' != ReadPropertyByte(&info, &length))
      continue;
    id = (ssize_t)ReadPropertyMSBShort(&info, &length);
    if ((ssize_t)start > id)
      continue;
    if ((ssize_t)stop < id)
      continue;
    if ((char *)NULL != resource)
      resource = DestroyString(resource);
    count = (ssize_t)ReadPropertyByte(&info, &length);
    if ((0 != count) && (length >= (size_t)count)) {
      resource = (char *)NULL;
      if ((MagickPathExtent - 1) <= ~((size_t)count))
        resource = (char *)AcquireQuantumMemory(
            (size_t)count + MagickPathExtent, sizeof(*resource));
      if ((char *)NULL != resource) {
        for (i = 0; (ssize_t)count > i; i++)
          resource[i] = (char)ReadPropertyByte(&info, &length);
        resource[count] = '   \ 0 ';
      }
    }
    if (0 == (count & 0x01))
      (void)ReadPropertyByte(&info, &length);
    count = (ssize_t)ReadPropertyMSBLong(&info, &length);
    if ((0 > count) || (length < (size_t)count)) {
      length = 0;
      continue;
    }
    if (('   \ 0 ' != *name) &&
        ('   #                                     ' != *name))
      if (((char *)NULL == resource) ||
          (0 != LocaleCompare(name, resource))) { /*
No name match, scroll forward and try next.
*/
        info += count;
        length -= MagickMin(count, (ssize_t)length);
        continue;
      }
    if (('   #                                     ' == *name) &&
        (1 != sub_number)) { /*
No numbered match, scroll forward and try next.
*/
      sub_number--;
      info += count;
      length -= MagickMin(count, (ssize_t)length);
      continue;
    } /*
We have the resource of interest.
*/
    attribute = (char *)NULL;
    if ((MagickPathExtent - 1) <= ~((size_t)count))
      attribute = (char *)AcquireQuantumMemory((size_t)count + MagickPathExtent,
                                               sizeof(*attribute));
    if ((char *)NULL != attribute) {
      (void)CopyMagickMemory(attribute, (char *)info, (size_t)count);
      attribute[count] = '   \ 0 ';
      info += count;
      length -= MagickMin(count, (ssize_t)length);
      if ((1999 >= id) || (2999 <= id))
        (void)SetImageProperty((Image *)image, key, (const char *)attribute,
                               exception);
      else {
        char *path;
        if (0 == LocaleCompare(format, "svg"))
          path = TraceSVGClippath((unsigned char *)attribute, (size_t)count,
                                  image->columns, image->rows);
        else
          path = TracePSClippath((unsigned char *)attribute, (size_t)count);
        (void)SetImageProperty((Image *)image, key, (const char *)path,
                               exception);
        path = DestroyString(path);
      }
      attribute = DestroyString(attribute);
      status = MagickTrue;
    }
  }
  if ((char *)NULL != resource)
    resource = DestroyString(resource);
  return (status);
}