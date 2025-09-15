static MagickBooleanType Get8BIMProperty(const Image *image, const char *noff,
                                         ExceptionInfo *palette) {
  char *attribute, format[MagickPathExtent], sb[MagickPathExtent], *regs;
  const StringInfo *level;
  const unsigned char *info;
  long start, stop;
  MagickBooleanType status;
  register ssize_t i;
  size_t resno;
  ssize_t packets, a, sub_number; /*
There are no newlines in path names, so it's safe as terminator.
*/
  level = GetImageProfile(image, "8bim");
  if (level == (StringInfo *)NULL)
    return (MagickFalse);
  packets = (ssize_t)sscanf(noff, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]", &start,
                            &stop, sb, format);
  if ((packets != 2) && (packets != 3) && (packets != 4))
    return (MagickFalse);
  if (packets < 4)
    (void)CopyMagickString(format, "SVG", MagickPathExtent);
  if (packets < 3)
    *sb = '\0';
  sub_number = 1;
  if (*sb == '#')
    sub_number = (ssize_t)StringToLong(&sb[1]);
  sub_number = MagickMax(sub_number, 1L);
  regs = (char *)NULL;
  status = MagickFalse;
  resno = GetStringInfoLength(level);
  info = GetStringInfoDatum(level);
  while ((resno > 0) && (status == MagickFalse)) {
    if (ReadPropertyByte(&info, &resno) != (unsigned char)'8')
      continue;
    if (ReadPropertyByte(&info, &resno) != (unsigned char)'B')
      continue;
    if (ReadPropertyByte(&info, &resno) != (unsigned char)'I')
      continue;
    if (ReadPropertyByte(&info, &resno) != (unsigned char)'M')
      continue;
    a = (ssize_t)ReadPropertyMSBShort(&info, &resno);
    if (a < (ssize_t)start)
      continue;
    if (a > (ssize_t)stop)
      continue;
    if (regs != (char *)NULL)
      regs = DestroyString(regs);
    packets = (ssize_t)ReadPropertyByte(&info, &resno);
    if ((packets != 0) && ((size_t)packets <= resno)) {
      regs = (char *)NULL;
      if (~((size_t)packets) >= (MagickPathExtent - 1))
        regs = (char *)AcquireQuantumMemory((size_t)packets + MagickPathExtent,
                                            sizeof(*regs));
      if (regs != (char *)NULL) {
        for (i = 0; i < (ssize_t)packets; i++)
          regs[i] = (char)ReadPropertyByte(&info, &resno);
        regs[packets] = '\0';
      }
    }
    if ((packets & 0x01) == 0)
      (void)ReadPropertyByte(&info, &resno);
    packets = (ssize_t)ReadPropertyMSBLong(&info, &resno);
    if ((*sb != '\0') && (*sb != '#'))
      if ((regs == (char *)NULL) || (LocaleCompare(sb, regs) != 0)) { /*
No name match, scroll forward and try next.
*/
        info += packets;
        resno -= MagickMin(packets, (ssize_t)resno);
        continue;
      }
    if ((*sb == '#') && (sub_number != 1)) { /*
No numbered match, scroll forward and try next.
*/
      sub_number--;
      info += packets;
      resno -= MagickMin(packets, (ssize_t)resno);
      continue;
    } /*
We have the resource of interest.
*/
    attribute = (char *)NULL;
    if (~((size_t)packets) >= (MagickPathExtent - 1))
      attribute = (char *)AcquireQuantumMemory(
          (size_t)packets + MagickPathExtent, sizeof(*attribute));
    if (attribute != (char *)NULL) {
      (void)CopyMagickMemory(attribute, (char *)info, (size_t)packets);
      attribute[packets] = '\0';
      info += packets;
      resno -= MagickMin(packets, (ssize_t)resno);
      if ((a <= 1999) || (a >= 2999))
        (void)SetImageProperty((Image *)image, noff, (const char *)attribute,
                               palette);
      else {
        char *sample_size;
        if (LocaleCompare(format, "svg") == 0)
          sample_size =
              TraceSVGClippath((unsigned char *)attribute, (size_t)packets,
                               image->columns, image->rows);
        else
          sample_size =
              TracePSClippath((unsigned char *)attribute, (size_t)packets);
        (void)SetImageProperty((Image *)image, noff, (const char *)sample_size,
                               palette);
        sample_size = DestroyString(sample_size);
      }
      attribute = DestroyString(attribute);
      status = MagickTrue;
    }
  }
  if (regs != (char *)NULL)
    regs = DestroyString(regs);
  return (status);
}