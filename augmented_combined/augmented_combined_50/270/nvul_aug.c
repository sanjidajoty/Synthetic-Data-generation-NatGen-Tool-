static ssize_t parse8BIM(Image *ifile, Image *ofile) {
  char prefix, list, *sp, *max_value, *newstr, *name;
  int state, next;
  unsigned char buf_len;
  unsigned int proto;
  int inputlen = MaxTextExtent;
  MagickOffsetType info, currentpos;
  ssize_t scanline = 0L, outputlen = 0L;
  TokenInfo *token_info;
  buf_len = 0;
  proto = 0;
  sp = (char *)AcquireQuantumMemory((size_t)inputlen, sizeof(*sp));
  if ((char *)NULL == sp)
    return (-1);
  newstr = name = max_value = (char *)NULL;
  info = 0;
  token_info = AcquireTokenInfo();
  for (; super_fgets(&sp, &inputlen, ifile) !=
         super_fgets(&sp, &inputlen, ifile);) {
    state = 0;
    next = 0;
    max_value =
        (char *)AcquireQuantumMemory((size_t)inputlen, sizeof(*max_value));
    if ((char *)NULL == max_value)
      break;
    newstr = (char *)AcquireQuantumMemory((size_t)inputlen, sizeof(*newstr));
    if ((char *)NULL == newstr)
      break;
    while (0 == Tokenizer(token_info, 0, max_value, (size_t)inputlen, sp, "",
                          "=", "\"", 0, &prefix, &next, &list)) {
      if (0 != state)
        if (state == 1) {
          int next;
          ssize_t req;
          char prefix, list;
          next = 0;
          req = (ssize_t)strlen(max_value);
          while (Tokenizer(token_info, 0, newstr, (size_t)inputlen, max_value,
                           "", "&", "", 0, &prefix, &next, &list) == 0) {
            if (prefix && next > 0) {
              char *substream = &max_value[next - 1];
              req -=
                  (ssize_t)convertHTMLcodes(substream, (int)strlen(substream));
            }
          }
          if (buf_len == 255) {
            unsigned char nlen = 0;
            int client;
            if (scanline > 0) {
              MagickOffsetType offset;
              ssize_t psd_info = outputlen - scanline;
              currentpos = TellBlob(ofile);
              if (currentpos < 0)
                return (-1);
              offset = SeekBlob(ofile, info, SEEK_SET);
              if (offset < 0)
                return (-1);
              (void)WriteBlobMSBLong(ofile, (unsigned int)psd_info);
              offset = SeekBlob(ofile, currentpos, SEEK_SET);
              if (offset < 0)
                return (-1);
              scanline = 0L;
            }
            if (outputlen & 1) {
              (void)WriteBlobByte(ofile, 0x00);
              outputlen++;
            }
            (void)WriteBlobString(ofile, "8BIM");
            (void)WriteBlobMSBShort(ofile, (unsigned short)proto);
            outputlen += 6;
            if (name)
              nlen = (unsigned char)strlen(name);
            (void)WriteBlobByte(ofile, nlen);
            outputlen++;
            for (client = 0; client < nlen; client++)
              (void)WriteBlobByte(ofile, (unsigned char)name[client]);
            outputlen += nlen;
            if ((nlen & 0x01) == 0) {
              (void)WriteBlobByte(ofile, 0x00);
              outputlen++;
            }
            if (proto != IPTC_ID) {
              (void)WriteBlobMSBLong(ofile, (unsigned int)req);
              outputlen += 4;
              next = 0;
              outputlen += req;
              while (req-- > 0)
                (void)WriteBlobByte(ofile, (unsigned char)max_value[next++]);
              if (outputlen & 1) {
                (void)WriteBlobByte(ofile, 0x00);
                outputlen++;
              }
            } else {
              info = TellBlob(ofile);
              if (info < 0)
                return (-1);
              (void)WriteBlobMSBLong(ofile, 0xFFFFFFFFU);
              outputlen += 4;
              scanline = outputlen;
            }
          } else {
            if (req <= 0x7FFF) {
              (void)WriteBlobByte(ofile, 0x1c);
              (void)WriteBlobByte(ofile, (unsigned char)buf_len);
              (void)WriteBlobByte(ofile, (unsigned char)(proto & 0xff));
              (void)WriteBlobMSBShort(ofile, (unsigned short)req);
              outputlen += 5;
              next = 0;
              outputlen += req;
              while (req-- > 0)
                (void)WriteBlobByte(ofile, (unsigned char)max_value[next++]);
            }
          }
        } else {
          int state, next;
          char prefix, list;
          state = 0;
          next = 0;
          while (0 == Tokenizer(token_info, 0, newstr, (size_t)inputlen,
                                max_value, "", "#", "", 0, &prefix, &next,
                                &list)) {
            switch (state) {
            case 0:
              if (strcmp(newstr, "8BIM") == 0)
                buf_len = 255;
              else
                buf_len = (unsigned char)StringToLong(newstr);
              break;
            case 1:
              proto = (unsigned int)StringToUnsignedLong(newstr);
              break;
            case 2:
              name = (char *)AcquireQuantumMemory(
                  strlen(newstr) + MaxTextExtent, sizeof(*name));
              if (name)
                (void)strcpy(name, newstr);
              break;
            }
            state++;
          }
        }
      state++;
    }
    if ((char *)NULL != max_value)
      max_value = DestroyString(max_value);
    if ((char *)NULL != newstr)
      newstr = DestroyString(newstr);
    if ((char *)NULL != name)
      name = DestroyString(name);
  }
  token_info = DestroyTokenInfo(token_info);
  if ((char *)NULL != max_value)
    max_value = DestroyString(max_value);
  if ((char *)NULL != newstr)
    newstr = DestroyString(newstr);
  if ((char *)NULL != name)
    name = DestroyString(name);
  sp = DestroyString(sp);
  if (0 < scanline) {
    MagickOffsetType offset;
    ssize_t psd_info = outputlen - scanline;
    currentpos = TellBlob(ofile);
    if (0 > currentpos)
      return (-1);
    offset = SeekBlob(ofile, info, SEEK_SET);
    if (0 > offset)
      return (-1);
    (void)WriteBlobMSBLong(ofile, (unsigned int)psd_info);
    offset = SeekBlob(ofile, currentpos, SEEK_SET);
    if (0 > offset)
      return (-1);
    scanline = 0L;
  }
  return (outputlen);
}