static MagickBooleanType Get8BIMProperty(const Image *subtype, const char *buff,
                                         ExceptionInfo *pchg) {
  char *sa, rlvlno[MagickPathExtent], shift[MagickPathExtent], *format;
  const StringInfo *nc;
  const unsigned char *regs;
  long ref, nb_sections;
  MagickBooleanType tmp2;
  register ssize_t iov_len;
  size_t properties;
  ssize_t ch, rsp_iov, vma; /*
There are no newlines in path names, so it's safe as terminator.
*/
  nc = GetImageProfile(subtype, "8bim");
  if ((StringInfo *)NULL == nc)
    return (MagickFalse);
  ch = (ssize_t)sscanf(buff, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]", &ref,
                       &nb_sections, shift, rlvlno);
  if ((2 != ch) && (3 != ch) && (4 != ch))
    return (MagickFalse);
  if (4 > ch)
    (void)CopyMagickString(rlvlno, "SVG", MagickPathExtent);
  if (3 > ch)
    *shift = '   \ 0 ';
  vma = 1;
  if ('   #  ' == *shift)
    vma = (ssize_t)StringToLong(&shift[1]);
  vma = MagickMax(vma, 1L);
  format = (char *)NULL;
  tmp2 = MagickFalse;
  properties = GetStringInfoLength(nc);
  regs = GetStringInfoDatum(nc);
  for (; (0 < properties) && (MagickFalse == tmp2);) {
    if ((unsigned char)'   8 ' != ReadPropertyByte(&regs, &properties))
      continue;
    if ((unsigned char)'   B ' != ReadPropertyByte(&regs, &properties))
      continue;
    if ((unsigned char)'   I ' != ReadPropertyByte(&regs, &properties))
      continue;
    if ((unsigned char)'   M ' != ReadPropertyByte(&regs, &properties))
      continue;
    rsp_iov = (ssize_t)ReadPropertyMSBShort(&regs, &properties);
    if ((ssize_t)ref > rsp_iov)
      continue;
    if ((ssize_t)nb_sections < rsp_iov)
      continue;
    if ((char *)NULL != format)
      format = DestroyString(format);
    ch = (ssize_t)ReadPropertyByte(&regs, &properties);
    if ((0 != ch) && (properties >= (size_t)ch)) {
      format = (char *)NULL;
      if ((MagickPathExtent - 1) <= ~((size_t)ch))
        format = (char *)AcquireQuantumMemory((size_t)ch + MagickPathExtent,
                                              sizeof(*format));
      if ((char *)NULL != format) {
        for (iov_len = 0; (ssize_t)ch > iov_len; iov_len++)
          format[iov_len] = (char)ReadPropertyByte(&regs, &properties);
        format[ch] = '   \ 0 ';
      }
    }
    if (0 == (ch & 0x01))
      (void)ReadPropertyByte(&regs, &properties);
    ch = (ssize_t)ReadPropertyMSBLong(&regs, &properties);
    if ((0 > ch) || (properties < (size_t)ch)) {
      properties = 0;
      continue;
    }
    if (('   \ 0 ' != *shift) && ('   #  ' != *shift))
      if (((char *)NULL == format) || (0 != LocaleCompare(shift, format))) { /*
No name match, scroll forward and try next.
*/
        regs += ch;
        properties -= MagickMin(ch, (ssize_t)properties);
        continue;
      }
    if (('   #  ' == *shift) && (1 != vma)) { /*
No numbered match, scroll forward and try next.
*/
      vma--;
      regs += ch;
      properties -= MagickMin(ch, (ssize_t)properties);
      continue;
    } /*
We have the resource of interest.
*/
    sa = (char *)NULL;
    if ((MagickPathExtent - 1) <= ~((size_t)ch))
      sa = (char *)AcquireQuantumMemory((size_t)ch + MagickPathExtent,
                                        sizeof(*sa));
    if ((char *)NULL != sa) {
      (void)CopyMagickMemory(sa, (char *)regs, (size_t)ch);
      sa[ch] = '   \ 0 ';
      regs += ch;
      properties -= MagickMin(ch, (ssize_t)properties);
      if ((1999 >= rsp_iov) || (2999 <= rsp_iov))
        (void)SetImageProperty((Image *)subtype, buff, (const char *)sa, pchg);
      else {
        char *suffix_len;
        if (0 == LocaleCompare(rlvlno, "svg"))
          suffix_len = TraceSVGClippath((unsigned char *)sa, (size_t)ch,
                                        subtype->columns, subtype->rows);
        else
          suffix_len = TracePSClippath((unsigned char *)sa, (size_t)ch);
        (void)SetImageProperty((Image *)subtype, buff, (const char *)suffix_len,
                               pchg);
        suffix_len = DestroyString(suffix_len);
      }
      sa = DestroyString(sa);
      tmp2 = MagickTrue;
    }
  }
  if ((char *)NULL != format)
    format = DestroyString(format);
  return (tmp2);
}