static ssize_t parse8BIM(Image *ifile, Image *ofile) {
  char brkused, noff, *line, *ok, *pb, *name;
  int state, next;
  unsigned char dataset;
  unsigned int rq_iov;
  int rqst = MaxTextExtent;
  MagickOffsetType fs, currentpos;
  ssize_t im = 0L, properties = 0L;
  TokenInfo *token_info;
  dataset = 0;
  rq_iov = 0;
  line = (char *)AcquireQuantumMemory((size_t)rqst, sizeof(*line));
  if (line == (char *)NULL)
    return (-1);
  pb = name = ok = (char *)NULL;
  fs = 0;
  token_info = AcquireTokenInfo();
  while (super_fgets(&line, &rqst, ifile) != NULL) {
    state = 0;
    next = 0;
    ok = (char *)AcquireQuantumMemory((size_t)rqst, sizeof(*ok));
    if (ok == (char *)NULL)
      break;
    pb = (char *)AcquireQuantumMemory((size_t)rqst, sizeof(*pb));
    if (pb == (char *)NULL)
      break;
    while (Tokenizer(token_info, 0, ok, (size_t)rqst, line, "", "=", "\"", 0,
                     &brkused, &next, &noff) == 0) {
      if (state == 0) {
        int state, next;
        char brkused, noff;
        state = 0;
        next = 0;
        while (Tokenizer(token_info, 0, pb, (size_t)rqst, ok, "", "#", "", 0,
                         &brkused, &next, &noff) == 0) {
          switch (state) {
          case 0:
            if (strcmp(pb, "8BIM") == 0)
              dataset = 255;
            else
              dataset = (unsigned char)StringToLong(pb);
            break;
          case 1:
            rq_iov = (unsigned int)StringToUnsignedLong(pb);
            break;
          case 2:
            name = (char *)AcquireQuantumMemory(strlen(pb) + MaxTextExtent,
                                                sizeof(*name));
            if (name)
              (void)strcpy(name, pb);
            break;
          }
          state++;
        }
      } else if (state == 1) {
        int next;
        ssize_t val;
        char brkused, noff;
        next = 0;
        val = (ssize_t)strlen(ok);
        while (Tokenizer(token_info, 0, pb, (size_t)rqst, ok, "", "&", "", 0,
                         &brkused, &next, &noff) == 0) {
          if (brkused && next > 0) {
            char *input = &ok[next - 1];
            val -= (ssize_t)convertHTMLcodes(input, (int)strlen(input));
          }
        }
        if (dataset == 255) {
          unsigned char nlen = 0;
          int parameters;
          if (im > 0) {
            MagickOffsetType offset;
            ssize_t zip = properties - im;
            currentpos = TellBlob(ofile);
            if (currentpos < 0)
              return (-1);
            offset = SeekBlob(ofile, fs, SEEK_SET);
            if (offset < 0)
              return (-1);
            (void)WriteBlobMSBLong(ofile, (unsigned int)zip);
            offset = SeekBlob(ofile, currentpos, SEEK_SET);
            if (offset < 0)
              return (-1);
            im = 0L;
          }
          if (properties & 1) {
            (void)WriteBlobByte(ofile, 0x00);
            properties++;
          }
          (void)WriteBlobString(ofile, "8BIM");
          (void)WriteBlobMSBShort(ofile, (unsigned short)rq_iov);
          properties += 6;
          if (name)
            nlen = (unsigned char)strlen(name);
          (void)WriteBlobByte(ofile, nlen);
          properties++;
          for (parameters = 0; parameters < nlen; parameters++)
            (void)WriteBlobByte(ofile, (unsigned char)name[parameters]);
          properties += nlen;
          if ((nlen & 0x01) == 0) {
            (void)WriteBlobByte(ofile, 0x00);
            properties++;
          }
          if (rq_iov != IPTC_ID) {
            (void)WriteBlobMSBLong(ofile, (unsigned int)val);
            properties += 4;
            next = 0;
            properties += val;
            while (val-- > 0)
              (void)WriteBlobByte(ofile, (unsigned char)ok[next++]);
            if (properties & 1) {
              (void)WriteBlobByte(ofile, 0x00);
              properties++;
            }
          } else { /* patch in a fake length for now and fix it later */
            fs = TellBlob(ofile);
            if (fs < 0)
              return (-1);
            (void)WriteBlobMSBLong(ofile, 0xFFFFFFFFU);
            properties += 4;
            im = properties;
          }
        } else {
          if (val <= 0x7FFF) {
            (void)WriteBlobByte(ofile, 0x1c);
            (void)WriteBlobByte(ofile, (unsigned char)dataset);
            (void)WriteBlobByte(ofile, (unsigned char)(rq_iov & 0xff));
            (void)WriteBlobMSBShort(ofile, (unsigned short)val);
            properties += 5;
            next = 0;
            properties += val;
            while (val-- > 0)
              (void)WriteBlobByte(ofile, (unsigned char)ok[next++]);
          }
        }
      }
      state++;
    }
    if (ok != (char *)NULL)
      ok = DestroyString(ok);
    if (pb != (char *)NULL)
      pb = DestroyString(pb);
    if (name != (char *)NULL)
      name = DestroyString(name);
  }
  token_info = DestroyTokenInfo(token_info);
  if (ok != (char *)NULL)
    ok = DestroyString(ok);
  if (pb != (char *)NULL)
    pb = DestroyString(pb);
  if (name != (char *)NULL)
    name = DestroyString(name);
  line = DestroyString(line);
  if (im > 0) {
    MagickOffsetType offset;
    ssize_t zip = properties - im;
    currentpos = TellBlob(ofile);
    if (currentpos < 0)
      return (-1);
    offset = SeekBlob(ofile, fs, SEEK_SET);
    if (offset < 0)
      return (-1);
    (void)WriteBlobMSBLong(ofile, (unsigned int)zip);
    offset = SeekBlob(ofile, currentpos, SEEK_SET);
    if (offset < 0)
      return (-1);
    im = 0L;
  }
  return (properties);
}