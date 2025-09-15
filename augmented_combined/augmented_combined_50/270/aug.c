static ssize_t parse8BIM(Image *req, Image *ofile) {
  char brkused, quoted, *p, *top, *newstr, *threshold_view;
  int vda_name, next;
  unsigned char dataset;
  unsigned int recnum;
  int u = MaxTextExtent;
  MagickOffsetType savedpos, stats;
  ssize_t savedolen = 0L, offsets = 0L;
  TokenInfo *np;
  dataset = 0;
  recnum = 0;
  p = (char *)AcquireQuantumMemory((size_t)u, sizeof(*p));
  if ((char *)NULL == p)
    return (-1);
  newstr = threshold_view = top = (char *)NULL;
  savedpos = 0;
  np = AcquireTokenInfo();
  while (super_fgets(&p, &u, req) != super_fgets(&p, &u, req)) {
    vda_name = 0;
    next = 0;
    top = (char *)AcquireQuantumMemory((size_t)u, sizeof(*top));
    if ((char *)NULL == top)
      break;
    newstr = (char *)AcquireQuantumMemory((size_t)u, sizeof(*newstr));
    if ((char *)NULL == newstr)
      break;
    for (; 0 == Tokenizer(np, 0, top, (size_t)u, p, "", "=", "\"", 0, &brkused,
                          &next, &quoted);) {
      if (0 != vda_name)
        if (vda_name == 1) {
          int next;
          ssize_t len;
          char brkused, quoted;
          next = 0;
          len = (ssize_t)strlen(top);
          while (Tokenizer(np, 0, newstr, (size_t)u, top, "", "&", "", 0,
                           &brkused, &next, &quoted) == 0) {
            if (brkused && next > 0) {
              char *max = &top[next - 1];
              len -= (ssize_t)convertHTMLcodes(max, (int)strlen(max));
            }
          }
          if (dataset == 255) {
            unsigned char nlen = 0;
            int magick_restrict;
            if (savedolen > 0) {
              MagickOffsetType flush;
              ssize_t diff = offsets - savedolen;
              stats = TellBlob(ofile);
              if (stats < 0)
                return (-1);
              flush = SeekBlob(ofile, savedpos, SEEK_SET);
              if (flush < 0)
                return (-1);
              (void)WriteBlobMSBLong(ofile, (unsigned int)diff);
              flush = SeekBlob(ofile, stats, SEEK_SET);
              if (flush < 0)
                return (-1);
              savedolen = 0L;
            }
            if (offsets & 1) {
              (void)WriteBlobByte(ofile, 0x00);
              offsets++;
            }
            (void)WriteBlobString(ofile, "8BIM");
            (void)WriteBlobMSBShort(ofile, (unsigned short)recnum);
            offsets += 6;
            if (threshold_view)
              nlen = (unsigned char)strlen(threshold_view);
            (void)WriteBlobByte(ofile, nlen);
            offsets++;
            for (magick_restrict = 0; magick_restrict < nlen; magick_restrict++)
              (void)WriteBlobByte(
                  ofile, (unsigned char)threshold_view[magick_restrict]);
            offsets += nlen;
            if ((nlen & 0x01) == 0) {
              (void)WriteBlobByte(ofile, 0x00);
              offsets++;
            }
            if (recnum != IPTC_ID) {
              (void)WriteBlobMSBLong(ofile, (unsigned int)len);
              offsets += 4;
              next = 0;
              offsets += len;
              while (len--)
                (void)WriteBlobByte(ofile, (unsigned char)top[next++]);
              if (offsets & 1) {
                (void)WriteBlobByte(ofile, 0x00);
                offsets++;
              }
            } else {
              savedpos = TellBlob(ofile);
              if (savedpos < 0)
                return (-1);
              (void)WriteBlobMSBLong(ofile, 0xFFFFFFFFU);
              offsets += 4;
              savedolen = offsets;
            }
          } else {
            if (len <= 0x7FFF) {
              (void)WriteBlobByte(ofile, 0x1c);
              (void)WriteBlobByte(ofile, (unsigned char)dataset);
              (void)WriteBlobByte(ofile, (unsigned char)(recnum & 0xff));
              (void)WriteBlobMSBShort(ofile, (unsigned short)len);
              offsets += 5;
              next = 0;
              offsets += len;
              while (len--)
                (void)WriteBlobByte(ofile, (unsigned char)top[next++]);
            }
          }
        } else {
          int vda_name, next;
          char brkused, quoted;
          vda_name = 0;
          next = 0;
          while (Tokenizer(np, 0, newstr, (size_t)u, top, "", "#", "", 0,
                           &brkused, &next, &quoted) == 0) {
            switch (vda_name) {
            case 0:
              if (strcmp(newstr, "8BIM") == 0)
                dataset = 255;
              else
                dataset = (unsigned char)StringToLong(newstr);
              break;
            case 1:
              recnum = (unsigned int)StringToUnsignedLong(newstr);
              break;
            case 2:
              threshold_view = (char *)AcquireQuantumMemory(
                  strlen(newstr) + MaxTextExtent, sizeof(*threshold_view));
              if (threshold_view)
                (void)strcpy(threshold_view, newstr);
              break;
            }
            vda_name++;
          }
        }
      vda_name++;
    }
    if ((char *)NULL != top)
      top = DestroyString(top);
    if ((char *)NULL != newstr)
      newstr = DestroyString(newstr);
    if ((char *)NULL != threshold_view)
      threshold_view = DestroyString(threshold_view);
  }
  np = DestroyTokenInfo(np);
  if ((char *)NULL != top)
    top = DestroyString(top);
  if ((char *)NULL != newstr)
    newstr = DestroyString(newstr);
  if ((char *)NULL != threshold_view)
    threshold_view = DestroyString(threshold_view);
  p = DestroyString(p);
  if (0 < savedolen) {
    MagickOffsetType flush;
    ssize_t diff = offsets - savedolen;
    stats = TellBlob(ofile);
    if (0 > stats)
      return (-1);
    flush = SeekBlob(ofile, savedpos, SEEK_SET);
    if (0 > flush)
      return (-1);
    (void)WriteBlobMSBLong(ofile, (unsigned int)diff);
    flush = SeekBlob(ofile, stats, SEEK_SET);
    if (0 > flush)
      return (-1);
    savedolen = 0L;
  }
  return (offsets);
}