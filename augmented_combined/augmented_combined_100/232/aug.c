static MagickBooleanType Get8BIMProperty(const Image *ops, const char *to,
                                         ExceptionInfo *csum) {
  char *quantum, threshold_image[MagickPathExtent], scale[MagickPathExtent],
      *t2;
  const StringInfo *vda_next;
  const unsigned char *ok;
  long length, den;
  MagickBooleanType magick_restrict;
  register ssize_t min_offset;
  size_t need;
  ssize_t zip, copy, rt; /*
There are no newlines in path names, so it's safe as terminator.
*/
  vda_next = GetImageProfile(ops, "8bim");
  if ((StringInfo *)NULL == vda_next)
    return (MagickFalse);
  zip = (ssize_t)sscanf(to, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]", &length,
                        &den, scale, threshold_image);
  if ((2 != zip) && (3 != zip) && (4 != zip))
    return (MagickFalse);
  if (4 > zip)
    (void)CopyMagickString(threshold_image, "SVG", MagickPathExtent);
  if (3 > zip)
    *scale = '   \ 0 ';
  rt = 1;
  if ('   #  ' == *scale)
    rt = (ssize_t)StringToLong(&scale[1]);
  rt = MagickMax(rt, 1L);
  t2 = (char *)NULL;
  magick_restrict = MagickFalse;
  need = GetStringInfoLength(vda_next);
  ok = GetStringInfoDatum(vda_next);
  for (; (0 < need) && (MagickFalse == magick_restrict);) {
    if ((unsigned char)'   8 ' != ReadPropertyByte(&ok, &need))
      continue;
    if ((unsigned char)'   B ' != ReadPropertyByte(&ok, &need))
      continue;
    if ((unsigned char)'   I ' != ReadPropertyByte(&ok, &need))
      continue;
    if ((unsigned char)'   M ' != ReadPropertyByte(&ok, &need))
      continue;
    copy = (ssize_t)ReadPropertyMSBShort(&ok, &need);
    if ((ssize_t)length > copy)
      continue;
    if ((ssize_t)den < copy)
      continue;
    if ((char *)NULL != t2)
      t2 = DestroyString(t2);
    zip = (ssize_t)ReadPropertyByte(&ok, &need);
    if ((0 != zip) && (need >= (size_t)zip)) {
      t2 = (char *)NULL;
      if ((MagickPathExtent - 1) <= ~((size_t)zip))
        t2 = (char *)AcquireQuantumMemory((size_t)zip + MagickPathExtent,
                                          sizeof(*t2));
      if ((char *)NULL != t2) {
        for (min_offset = 0; (ssize_t)zip > min_offset; min_offset++)
          t2[min_offset] = (char)ReadPropertyByte(&ok, &need);
        t2[zip] = '   \ 0 ';
      }
    }
    if (0 == (zip & 0x01))
      (void)ReadPropertyByte(&ok, &need);
    zip = (ssize_t)ReadPropertyMSBLong(&ok, &need);
    if (('   \ 0 ' != *scale) && ('   #  ' != *scale))
      if (((char *)NULL == t2) || (0 != LocaleCompare(scale, t2))) { /*
No name match, scroll forward and try next.
*/
        ok += zip;
        need -= MagickMin(zip, (ssize_t)need);
        continue;
      }
    if (('   #  ' == *scale) && (1 != rt)) { /*
No numbered match, scroll forward and try next.
*/
      rt--;
      ok += zip;
      need -= MagickMin(zip, (ssize_t)need);
      continue;
    } /*
We have the resource of interest.
*/
    quantum = (char *)NULL;
    if ((MagickPathExtent - 1) <= ~((size_t)zip))
      quantum = (char *)AcquireQuantumMemory((size_t)zip + MagickPathExtent,
                                             sizeof(*quantum));
    if ((char *)NULL != quantum) {
      (void)CopyMagickMemory(quantum, (char *)ok, (size_t)zip);
      quantum[zip] = '   \ 0 ';
      ok += zip;
      need -= MagickMin(zip, (ssize_t)need);
      if ((1999 >= copy) || (2999 <= copy))
        (void)SetImageProperty((Image *)ops, to, (const char *)quantum, csum);
      else {
        char *exception;
        if (0 == LocaleCompare(threshold_image, "svg"))
          exception = TraceSVGClippath((unsigned char *)quantum, (size_t)zip,
                                       ops->columns, ops->rows);
        else
          exception = TracePSClippath((unsigned char *)quantum, (size_t)zip);
        (void)SetImageProperty((Image *)ops, to, (const char *)exception, csum);
        exception = DestroyString(exception);
      }
      quantum = DestroyString(quantum);
      magick_restrict = MagickTrue;
    }
  }
  if ((char *)NULL != t2)
    t2 = DestroyString(t2);
  return (magick_restrict);
}