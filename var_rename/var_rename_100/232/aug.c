static MagickBooleanType Get8BIMProperty(const Image *resp, const char *vector,
                                         ExceptionInfo *sample_size) {
  char *zalloc, idx[MagickPathExtent], unknown3[MagickPathExtent], *desc;
  const StringInfo *node;
  const unsigned char *sym;
  long width, f;
  MagickBooleanType header;
  register ssize_t mode;
  size_t plane;
  ssize_t pchg, endp, str_start; /*
There are no newlines in path names, so it's safe as terminator.
*/
  node = GetImageProfile(resp, "8bim");
  if (node == (StringInfo *)NULL)
    return (MagickFalse);
  pchg = (ssize_t)sscanf(vector, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]", &width,
                         &f, unknown3, idx);
  if ((pchg != 2) && (pchg != 3) && (pchg != 4))
    return (MagickFalse);
  if (pchg < 4)
    (void)CopyMagickString(idx, "SVG", MagickPathExtent);
  if (pchg < 3)
    *unknown3 = '\0';
  str_start = 1;
  if (*unknown3 == '#')
    str_start = (ssize_t)StringToLong(&unknown3[1]);
  str_start = MagickMax(str_start, 1L);
  desc = (char *)NULL;
  header = MagickFalse;
  plane = GetStringInfoLength(node);
  sym = GetStringInfoDatum(node);
  while ((plane > 0) && (header == MagickFalse)) {
    if (ReadPropertyByte(&sym, &plane) != (unsigned char)'8')
      continue;
    if (ReadPropertyByte(&sym, &plane) != (unsigned char)'B')
      continue;
    if (ReadPropertyByte(&sym, &plane) != (unsigned char)'I')
      continue;
    if (ReadPropertyByte(&sym, &plane) != (unsigned char)'M')
      continue;
    endp = (ssize_t)ReadPropertyMSBShort(&sym, &plane);
    if (endp < (ssize_t)width)
      continue;
    if (endp > (ssize_t)f)
      continue;
    if (desc != (char *)NULL)
      desc = DestroyString(desc);
    pchg = (ssize_t)ReadPropertyByte(&sym, &plane);
    if ((pchg != 0) && ((size_t)pchg <= plane)) {
      desc = (char *)NULL;
      if (~((size_t)pchg) >= (MagickPathExtent - 1))
        desc = (char *)AcquireQuantumMemory((size_t)pchg + MagickPathExtent,
                                            sizeof(*desc));
      if (desc != (char *)NULL) {
        for (mode = 0; mode < (ssize_t)pchg; mode++)
          desc[mode] = (char)ReadPropertyByte(&sym, &plane);
        desc[pchg] = '\0';
      }
    }
    if ((pchg & 0x01) == 0)
      (void)ReadPropertyByte(&sym, &plane);
    pchg = (ssize_t)ReadPropertyMSBLong(&sym, &plane);
    if ((*unknown3 != '\0') && (*unknown3 != '#'))
      if ((desc == (char *)NULL) || (LocaleCompare(unknown3, desc) != 0)) { /*
No name match, scroll forward and try next.
*/
        sym += pchg;
        plane -= MagickMin(pchg, (ssize_t)plane);
        continue;
      }
    if ((*unknown3 == '#') && (str_start != 1)) { /*
No numbered match, scroll forward and try next.
*/
      str_start--;
      sym += pchg;
      plane -= MagickMin(pchg, (ssize_t)plane);
      continue;
    } /*
We have the resource of interest.
*/
    zalloc = (char *)NULL;
    if (~((size_t)pchg) >= (MagickPathExtent - 1))
      zalloc = (char *)AcquireQuantumMemory((size_t)pchg + MagickPathExtent,
                                            sizeof(*zalloc));
    if (zalloc != (char *)NULL) {
      (void)CopyMagickMemory(zalloc, (char *)sym, (size_t)pchg);
      zalloc[pchg] = '\0';
      sym += pchg;
      plane -= MagickMin(pchg, (ssize_t)plane);
      if ((endp <= 1999) || (endp >= 2999))
        (void)SetImageProperty((Image *)resp, vector, (const char *)zalloc,
                               sample_size);
      else {
        char *q;
        if (LocaleCompare(idx, "svg") == 0)
          q = TraceSVGClippath((unsigned char *)zalloc, (size_t)pchg,
                               resp->columns, resp->rows);
        else
          q = TracePSClippath((unsigned char *)zalloc, (size_t)pchg);
        (void)SetImageProperty((Image *)resp, vector, (const char *)q,
                               sample_size);
        q = DestroyString(q);
      }
      zalloc = DestroyString(zalloc);
      header = MagickTrue;
    }
  }
  if (desc != (char *)NULL)
    desc = DestroyString(desc);
  return (header);
}