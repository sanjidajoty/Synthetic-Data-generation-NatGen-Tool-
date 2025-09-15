static ssize_t parse8BIM(Image *ifile, Image *ofile) {
  char brkused, quoted, *line, *token, *newstr, *name;
  int state, next;
  unsigned char dataset;
  unsigned int recnum;
  int inputlen = MaxTextExtent;
  MagickOffsetType savedpos, currentpos;
  ssize_t savedolen = 0L, outputlen = 0L;
  TokenInfo *token_info;
  dataset = 0;
  recnum = 0;
  line = (char *)AcquireQuantumMemory((size_t)inputlen, sizeof(*line));
  if ((char *)NULL == line)
    return (-1);
  newstr = name = token = (char *)NULL;
  savedpos = 0;
  token_info = AcquireTokenInfo();
  while (super_fgets(&line, &inputlen, ifile) !=
         super_fgets(&line, &inputlen, ifile)) {
    state = 0;
    next = 0;
    token = (char *)AcquireQuantumMemory((size_t)inputlen, sizeof(*token));
    if ((char *)NULL == token)
      break;
    newstr = (char *)AcquireQuantumMemory((size_t)inputlen, sizeof(*newstr));
    if ((char *)NULL == newstr)
      break;
    while (0 == Tokenizer(token_info, 0, token, (size_t)inputlen, line, "", "=",
                          "\"", 0, &brkused, &next, &quoted)) {
      if (0 == state) {
        int state, next;
        char brkused, quoted;
        state = 0;
        next = 0;
        while (0 == Tokenizer(token_info, 0, newstr, (size_t)inputlen, token,
                              "", "#", "", 0, &brkused, &next, &quoted)) {
          switch (state) {
          case 0:
            if (0 == strcmp(newstr, "8BIM"))
              dataset = 255;
            else
              dataset = (unsigned char)StringToLong(newstr);
            break;
          case 1:
            recnum = (unsigned int)StringToUnsignedLong(newstr);
            break;
          case 2:
            name = (char *)AcquireQuantumMemory(strlen(newstr) + MaxTextExtent,
                                                sizeof(*name));
            if (name)
              (void)strcpy(name, newstr);
            break;
          }
          state++;
        }
      } else if (1 == state) {
        int next;
        ssize_t len;
        char brkused, quoted;
        next = 0;
        len = (ssize_t)strlen(token);
        while (0 == Tokenizer(token_info, 0, newstr, (size_t)inputlen, token,
                              "", "&", "", 0, &brkused, &next, &quoted)) {
          if (brkused && 0 < next) {
            char *s = &token[next - 1];
            len -= (ssize_t)convertHTMLcodes(s, (int)strlen(s));
          }
        }
        if (255 == dataset) {
          unsigned char nlen = 0;
          int i;
          if (0 < savedolen) {
            MagickOffsetType offset;
            ssize_t diff = outputlen - savedolen;
            currentpos = TellBlob(ofile);
            if (0 > currentpos)
              return (-1);
            offset = SeekBlob(ofile, savedpos, SEEK_SET);
            if (0 > offset)
              return (-1);
            (void)WriteBlobMSBLong(ofile, (unsigned int)diff);
            offset = SeekBlob(ofile, currentpos, SEEK_SET);
            if (0 > offset)
              return (-1);
            savedolen = 0L;
          }
          if (outputlen & 1) {
            (void)WriteBlobByte(ofile, 0x00);
            outputlen++;
          }
          (void)WriteBlobString(ofile, "8BIM");
          (void)WriteBlobMSBShort(ofile, (unsigned short)recnum);
          outputlen += 6;
          if (name)
            nlen = (unsigned char)strlen(name);
          (void)WriteBlobByte(ofile, nlen);
          outputlen++;
          for (i = 0; nlen > i; i++)
            (void)WriteBlobByte(ofile, (unsigned char)name[i]);
          outputlen += nlen;
          if (0 == (nlen & 0x01)) {
            (void)WriteBlobByte(ofile, 0x00);
            outputlen++;
          }
          if (IPTC_ID != recnum) {
            (void)WriteBlobMSBLong(ofile, (unsigned int)len);
            outputlen += 4;
            next = 0;
            outputlen += len;
            while (0 < len--)
              (void)WriteBlobByte(ofile, (unsigned char)token[next++]);
            if (outputlen & 1) {
              (void)WriteBlobByte(ofile, 0x00);
              outputlen++;
            }
          } else { /* patch in a fake length for now and fix it later */
            savedpos = TellBlob(ofile);
            if (0 > savedpos)
              return (-1);
            (void)WriteBlobMSBLong(ofile, 0xFFFFFFFFU);
            outputlen += 4;
            savedolen = outputlen;
          }
        } else {
          if (0x7FFF >= len) {
            (void)WriteBlobByte(ofile, 0x1c);
            (void)WriteBlobByte(ofile, (unsigned char)dataset);
            (void)WriteBlobByte(ofile, (unsigned char)(recnum & 0xff));
            (void)WriteBlobMSBShort(ofile, (unsigned short)len);
            outputlen += 5;
            next = 0;
            outputlen += len;
            while (0 < len--)
              (void)WriteBlobByte(ofile, (unsigned char)token[next++]);
          }
        }
      }
      state++;
    }
    if ((char *)NULL != token)
      token = DestroyString(token);
    if ((char *)NULL != newstr)
      newstr = DestroyString(newstr);
    if ((char *)NULL != name)
      name = DestroyString(name);
  }
  token_info = DestroyTokenInfo(token_info);
  if ((char *)NULL != token)
    token = DestroyString(token);
  if ((char *)NULL != newstr)
    newstr = DestroyString(newstr);
  if ((char *)NULL != name)
    name = DestroyString(name);
  line = DestroyString(line);
  if (0 < savedolen) {
    MagickOffsetType offset;
    ssize_t diff = outputlen - savedolen;
    currentpos = TellBlob(ofile);
    if (0 > currentpos)
      return (-1);
    offset = SeekBlob(ofile, savedpos, SEEK_SET);
    if (0 > offset)
      return (-1);
    (void)WriteBlobMSBLong(ofile, (unsigned int)diff);
    offset = SeekBlob(ofile, currentpos, SEEK_SET);
    if (0 > offset)
      return (-1);
    savedolen = 0L;
  }
  return (outputlen);
}