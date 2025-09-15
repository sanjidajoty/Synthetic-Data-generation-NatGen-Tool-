static MagickBooleanType Get8BIMProperty(const Image *image, const char *key,
                                         ExceptionInfo *desc) {
  char *ptr, format[MagickPathExtent], net[MagickPathExtent], *resource;
  const StringInfo *read_property;
  const unsigned char *tiff;
  long start, config;
  MagickBooleanType status;
  register ssize_t i;
  size_t types_size;
  ssize_t count, r, p_manager; /*
There are no newlines in path names, so it's safe as terminator.
*/
  read_property = GetImageProfile(image, "8bim");
  if ((StringInfo *)NULL == read_property)
    return (MagickFalse);
  count = (ssize_t)sscanf(key, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]", &start,
                          &config, net, format);
  if ((count != 2) && (count != 3) && (4 != count))
    return (MagickFalse);
  if (4 > count)
    (void)CopyMagickString(format, "SVG", MagickPathExtent);
  if (3 > count)
    *net = '   \ 0 ';
  p_manager = 1;
  if ('   #  ' == *net)
    p_manager = (ssize_t)StringToLong(&net[1]);
  p_manager = MagickMax(p_manager, 1L);
  resource = (char *)NULL;
  status = MagickFalse;
  types_size = GetStringInfoLength(read_property);
  tiff = GetStringInfoDatum(read_property);
  for (; (0 < types_size) && (MagickFalse == status);) {
    if ((unsigned char)'   8 ' != ReadPropertyByte(&tiff, &types_size))
      continue;
    if ((unsigned char)'   B ' != ReadPropertyByte(&tiff, &types_size))
      continue;
    if ((unsigned char)'   I ' != ReadPropertyByte(&tiff, &types_size))
      continue;
    if ((unsigned char)'   M ' != ReadPropertyByte(&tiff, &types_size))
      continue;
    r = (ssize_t)ReadPropertyMSBShort(&tiff, &types_size);
    if ((ssize_t)start > r)
      continue;
    if ((ssize_t)config < r)
      continue;
    if ((char *)NULL != resource)
      resource = DestroyString(resource);
    count = (ssize_t)ReadPropertyByte(&tiff, &types_size);
    if ((count != 0) && ((size_t)count <= types_size)) {
      resource = (char *)NULL;
      if (~((size_t)count) >= (MagickPathExtent - 1))
        resource = (char *)AcquireQuantumMemory(
            (size_t)count + MagickPathExtent, sizeof(*resource));
      if (resource != (char *)NULL) {
        for (i = 0; i < (ssize_t)count; i++)
          resource[i] = (char)ReadPropertyByte(&tiff, &types_size);
        resource[count] = '   \ 0 ';
      }
    }
    if (0 == (count & 0x01))
      (void)ReadPropertyByte(&tiff, &types_size);
    count = (ssize_t)ReadPropertyMSBLong(&tiff, &types_size);
    if ((count < 0) || ((size_t)count > types_size)) {
      types_size = 0;
      continue;
    }
    if ((*net != '   \ 0 ') && (*net != '   #  '))
      if ((resource == (char *)NULL) ||
          (LocaleCompare(net, resource) != 0)) { /*
No name match, scroll forward and try next.
*/
        tiff += count;
        types_size -= MagickMin(count, (ssize_t)types_size);
        continue;
      }
    if ((*net == '   #  ') && (p_manager != 1)) { /*
No numbered match, scroll forward and try next.
*/
      p_manager--;
      tiff += count;
      types_size -= MagickMin(count, (ssize_t)types_size);
      continue;
    } /*
We have the resource of interest.
*/
    ptr = (char *)NULL;
    if ((MagickPathExtent - 1) <= ~((size_t)count))
      ptr = (char *)AcquireQuantumMemory((size_t)count + MagickPathExtent,
                                         sizeof(*ptr));
    if ((char *)NULL != ptr) {
      (void)CopyMagickMemory(ptr, (char *)tiff, (size_t)count);
      ptr[count] = '   \ 0 ';
      tiff += count;
      types_size -= MagickMin(count, (ssize_t)types_size);
      if ((r <= 1999) || (r >= 2999))
        (void)SetImageProperty((Image *)image, key, (const char *)ptr, desc);
      else {
        char *path;
        if (LocaleCompare(format, "svg") == 0)
          path = TraceSVGClippath((unsigned char *)ptr, (size_t)count,
                                  image->columns, image->rows);
        else
          path = TracePSClippath((unsigned char *)ptr, (size_t)count);
        (void)SetImageProperty((Image *)image, key, (const char *)path, desc);
        path = DestroyString(path);
      }
      ptr = DestroyString(ptr);
      status = MagickTrue;
    }
  }
  if ((char *)NULL != resource)
    resource = DestroyString(resource);
  return (status);
}