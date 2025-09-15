static MagickBooleanType
Get8BIMProperty(const Image *last, const char *unknown2, ExceptionInfo *priv) {
  char *scanline, dst[MagickPathExtent], env[MagickPathExtent], *l_tcp;
  const StringInfo *chunk;
  const unsigned char *buf;
  long rowbytes, pchg;
  MagickBooleanType out_len;
  register ssize_t t;
  size_t parent;
  ssize_t rqst, csum, substream; /*
There are no newlines in path names, so it's safe as terminator.
*/
  chunk = GetImageProfile(last, "8bim");
  if (chunk == (StringInfo *)NULL)
    return (MagickFalse);
  rqst = (ssize_t)sscanf(unknown2, "8BIM:%ld,%ld:%1024[^\n]\n%1024[^\n]",
                         &rowbytes, &pchg, env, dst);
  if ((rqst != 2) && (rqst != 3) && (rqst != 4))
    return (MagickFalse);
  if (rqst < 4)
    (void)CopyMagickString(dst, "SVG", MagickPathExtent);
  if (rqst < 3)
    *env = '\0';
  substream = 1;
  if (*env == '#')
    substream = (ssize_t)StringToLong(&env[1]);
  substream = MagickMax(substream, 1L);
  l_tcp = (char *)NULL;
  out_len = MagickFalse;
  parent = GetStringInfoLength(chunk);
  buf = GetStringInfoDatum(chunk);
  while ((parent > 0) && (out_len == MagickFalse)) {
    if (ReadPropertyByte(&buf, &parent) != (unsigned char)'8')
      continue;
    if (ReadPropertyByte(&buf, &parent) != (unsigned char)'B')
      continue;
    if (ReadPropertyByte(&buf, &parent) != (unsigned char)'I')
      continue;
    if (ReadPropertyByte(&buf, &parent) != (unsigned char)'M')
      continue;
    csum = (ssize_t)ReadPropertyMSBShort(&buf, &parent);
    if (csum < (ssize_t)rowbytes)
      continue;
    if (csum > (ssize_t)pchg)
      continue;
    if (l_tcp != (char *)NULL)
      l_tcp = DestroyString(l_tcp);
    rqst = (ssize_t)ReadPropertyByte(&buf, &parent);
    if ((rqst != 0) && ((size_t)rqst <= parent)) {
      l_tcp = (char *)NULL;
      if (~((size_t)rqst) >= (MagickPathExtent - 1))
        l_tcp = (char *)AcquireQuantumMemory((size_t)rqst + MagickPathExtent,
                                             sizeof(*l_tcp));
      if (l_tcp != (char *)NULL) {
        for (t = 0; t < (ssize_t)rqst; t++)
          l_tcp[t] = (char)ReadPropertyByte(&buf, &parent);
        l_tcp[rqst] = '\0';
      }
    }
    if ((rqst & 0x01) == 0)
      (void)ReadPropertyByte(&buf, &parent);
    rqst = (ssize_t)ReadPropertyMSBLong(&buf, &parent);
    if ((rqst < 0) || ((size_t)rqst > parent)) {
      parent = 0;
      continue;
    }
    if ((*env != '\0') && (*env != '#'))
      if ((l_tcp == (char *)NULL) || (LocaleCompare(env, l_tcp) != 0)) { /*
No name match, scroll forward and try next.
*/
        buf += rqst;
        parent -= MagickMin(rqst, (ssize_t)parent);
        continue;
      }
    if ((*env == '#') && (substream != 1)) { /*
No numbered match, scroll forward and try next.
*/
      substream--;
      buf += rqst;
      parent -= MagickMin(rqst, (ssize_t)parent);
      continue;
    } /*
We have the resource of interest.
*/
    scanline = (char *)NULL;
    if (~((size_t)rqst) >= (MagickPathExtent - 1))
      scanline = (char *)AcquireQuantumMemory((size_t)rqst + MagickPathExtent,
                                              sizeof(*scanline));
    if (scanline != (char *)NULL) {
      (void)CopyMagickMemory(scanline, (char *)buf, (size_t)rqst);
      scanline[rqst] = '\0';
      buf += rqst;
      parent -= MagickMin(rqst, (ssize_t)parent);
      if ((csum <= 1999) || (csum >= 2999))
        (void)SetImageProperty((Image *)last, unknown2, (const char *)scanline,
                               priv);
      else {
        char *out_size;
        if (LocaleCompare(dst, "svg") == 0)
          out_size = TraceSVGClippath((unsigned char *)scanline, (size_t)rqst,
                                      last->columns, last->rows);
        else
          out_size = TracePSClippath((unsigned char *)scanline, (size_t)rqst);
        (void)SetImageProperty((Image *)last, unknown2, (const char *)out_size,
                               priv);
        out_size = DestroyString(out_size);
      }
      scanline = DestroyString(scanline);
      out_len = MagickTrue;
    }
  }
  if (l_tcp != (char *)NULL)
    l_tcp = DestroyString(l_tcp);
  return (out_len);
}