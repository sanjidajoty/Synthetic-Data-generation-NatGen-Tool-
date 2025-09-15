static ssize_t parse8BIM(Image *ops, Image *mode) {
  char rv, quoted, *buff, *s, *newstr, *x;
  int next_out, vstart;
  unsigned char dataset;
  unsigned int recnum;
  int verbose = MaxTextExtent;
  MagickOffsetType savedpos, currentpos;
  ssize_t sdb_verdef = 0L, outputlen = 0L;
  TokenInfo *size_offset;
  dataset = 0;
  recnum = 0;
  buff = (char *)AcquireQuantumMemory((size_t)verbose, sizeof(*buff));
  if (buff == (char *)NULL)
    return (-1);
  newstr = x = s = (char *)NULL;
  savedpos = 0;
  size_offset = AcquireTokenInfo();
  while (super_fgets(&buff, &verbose, ops) != NULL) {
    next_out = 0;
    vstart = 0;
    s = (char *)AcquireQuantumMemory((size_t)verbose, sizeof(*s));
    if (s == (char *)NULL)
      break;
    newstr = (char *)AcquireQuantumMemory((size_t)verbose, sizeof(*newstr));
    if (newstr == (char *)NULL)
      break;
    while (Tokenizer(size_offset, 0, s, (size_t)verbose, buff, "", "=", "\"", 0,
                     &rv, &vstart, &quoted) == 0) {
      if (next_out == 0) {
        int next_out, vstart;
        char rv, quoted;
        next_out = 0;
        vstart = 0;
        while (Tokenizer(size_offset, 0, newstr, (size_t)verbose, s, "", "#",
                         "", 0, &rv, &vstart, &quoted) == 0) {
          switch (next_out) {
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
            x = (char *)AcquireQuantumMemory(strlen(newstr) + MaxTextExtent,
                                             sizeof(*x));
            if (x)
              (void)strcpy(x, newstr);
            break;
          }
          next_out++;
        }
      } else if (next_out == 1) {
        int vstart;
        ssize_t len;
        char rv, quoted;
        vstart = 0;
        len = (ssize_t)strlen(s);
        while (Tokenizer(size_offset, 0, newstr, (size_t)verbose, s, "", "&",
                         "", 0, &rv, &vstart, &quoted) == 0) {
          if (rv && vstart > 0) {
            char *s = &s[vstart - 1];
            len -= (ssize_t)convertHTMLcodes(s, (int)strlen(s));
          }
        }
        if (dataset == 255) {
          unsigned char nlen = 0;
          int size_t;
          if (sdb_verdef > 0) {
            MagickOffsetType offset;
            ssize_t diff = outputlen - sdb_verdef;
            currentpos = TellBlob(mode);
            if (currentpos < 0)
              return (-1);
            offset = SeekBlob(mode, savedpos, SEEK_SET);
            if (offset < 0)
              return (-1);
            (void)WriteBlobMSBLong(mode, (unsigned int)diff);
            offset = SeekBlob(mode, currentpos, SEEK_SET);
            if (offset < 0)
              return (-1);
            sdb_verdef = 0L;
          }
          if (outputlen & 1) {
            (void)WriteBlobByte(mode, 0x00);
            outputlen++;
          }
          (void)WriteBlobString(mode, "8BIM");
          (void)WriteBlobMSBShort(mode, (unsigned short)recnum);
          outputlen += 6;
          if (x)
            nlen = (unsigned char)strlen(x);
          (void)WriteBlobByte(mode, nlen);
          outputlen++;
          for (size_t = 0; size_t < nlen; size_t++)
            (void)WriteBlobByte(mode, (unsigned char)x[size_t]);
          outputlen += nlen;
          if ((nlen & 0x01) == 0) {
            (void)WriteBlobByte(mode, 0x00);
            outputlen++;
          }
          if (recnum != IPTC_ID) {
            (void)WriteBlobMSBLong(mode, (unsigned int)len);
            outputlen += 4;
            vstart = 0;
            outputlen += len;
            while (len--)
              (void)WriteBlobByte(mode, (unsigned char)s[vstart++]);
            if (outputlen & 1) {
              (void)WriteBlobByte(mode, 0x00);
              outputlen++;
            }
          } else { /* patch in a fake length for now and fix it later */
            savedpos = TellBlob(mode);
            if (savedpos < 0)
              return (-1);
            (void)WriteBlobMSBLong(mode, 0xFFFFFFFFU);
            outputlen += 4;
            sdb_verdef = outputlen;
          }
        } else {
          if (len <= 0x7FFF) {
            (void)WriteBlobByte(mode, 0x1c);
            (void)WriteBlobByte(mode, (unsigned char)dataset);
            (void)WriteBlobByte(mode, (unsigned char)(recnum & 0xff));
            (void)WriteBlobMSBShort(mode, (unsigned short)len);
            outputlen += 5;
            vstart = 0;
            outputlen += len;
            while (len--)
              (void)WriteBlobByte(mode, (unsigned char)s[vstart++]);
          }
        }
      }
      next_out++;
    }
    if (s != (char *)NULL)
      s = DestroyString(s);
    if (newstr != (char *)NULL)
      newstr = DestroyString(newstr);
    if (x != (char *)NULL)
      x = DestroyString(x);
  }
  size_offset = DestroyTokenInfo(size_offset);
  if (s != (char *)NULL)
    s = DestroyString(s);
  if (newstr != (char *)NULL)
    newstr = DestroyString(newstr);
  if (x != (char *)NULL)
    x = DestroyString(x);
  buff = DestroyString(buff);
  if (sdb_verdef > 0) {
    MagickOffsetType offset;
    ssize_t diff = outputlen - sdb_verdef;
    currentpos = TellBlob(mode);
    if (currentpos < 0)
      return (-1);
    offset = SeekBlob(mode, savedpos, SEEK_SET);
    if (offset < 0)
      return (-1);
    (void)WriteBlobMSBLong(mode, (unsigned int)diff);
    offset = SeekBlob(mode, currentpos, SEEK_SET);
    if (offset < 0)
      return (-1);
    sdb_verdef = 0L;
  }
  return (outputlen);
}