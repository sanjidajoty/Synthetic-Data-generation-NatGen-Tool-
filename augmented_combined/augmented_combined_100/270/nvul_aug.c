static ssize_t parse8BIM(Image *handle, Image *start) {
  char temp, next_image, *sym_count, *regs, *bits, *image_info;
  int b, rsp_iov;
  unsigned char context;
  unsigned int resp_buftype;
  int diff = MaxTextExtent;
  MagickOffsetType config, req;
  ssize_t success = 0L, prefix = 0L;
  TokenInfo *cur;
  context = 0;
  resp_buftype = 0;
  sym_count = (char *)AcquireQuantumMemory((size_t)diff, sizeof(*sym_count));
  if ((char *)NULL == sym_count)
    return (-1);
  bits = image_info = regs = (char *)NULL;
  config = 0;
  cur = AcquireTokenInfo();
  for (; super_fgets(&sym_count, &diff, handle) !=
         super_fgets(&sym_count, &diff, handle);) {
    b = 0;
    rsp_iov = 0;
    regs = (char *)AcquireQuantumMemory((size_t)diff, sizeof(*regs));
    if ((char *)NULL == regs)
      break;
    bits = (char *)AcquireQuantumMemory((size_t)diff, sizeof(*bits));
    if ((char *)NULL == bits)
      break;
    while (0 == Tokenizer(cur, 0, regs, (size_t)diff, sym_count, "", "=", "\"",
                          0, &temp, &rsp_iov, &next_image)) {
      if (0 != b)
        if (1 == b) {
          int rsp_iov;
          ssize_t stats;
          char temp, next_image;
          rsp_iov = 0;
          stats = (ssize_t)strlen(regs);
          while (0 == Tokenizer(cur, 0, bits, (size_t)diff, regs, "", "&", "",
                                0, &temp, &rsp_iov, &next_image)) {
            if (temp && 0 < rsp_iov) {
              char *buffer = &regs[rsp_iov - 1];
              stats -= (ssize_t)convertHTMLcodes(buffer, (int)strlen(buffer));
            }
          }
          if (255 == context) {
            unsigned char suffix_len = 0;
            int alpha;
            if (0 < success) {
              MagickOffsetType traits;
              ssize_t compno = prefix - success;
              req = TellBlob(start);
              if (0 > req)
                return (-1);
              traits = SeekBlob(start, config, SEEK_SET);
              if (0 > traits)
                return (-1);
              (void)WriteBlobMSBLong(start, (unsigned int)compno);
              traits = SeekBlob(start, req, SEEK_SET);
              if (0 > traits)
                return (-1);
              success = 0L;
            }
            if (prefix & 1) {
              (void)WriteBlobByte(start, 0x00);
              prefix++;
            }
            (void)WriteBlobString(start, "8BIM");
            (void)WriteBlobMSBShort(start, (unsigned short)resp_buftype);
            prefix += 6;
            if (image_info)
              suffix_len = (unsigned char)strlen(image_info);
            (void)WriteBlobByte(start, suffix_len);
            prefix++;
            for (alpha = 0; suffix_len > alpha; alpha++)
              (void)WriteBlobByte(start, (unsigned char)image_info[alpha]);
            prefix += suffix_len;
            if (0 == (suffix_len & 0x01)) {
              (void)WriteBlobByte(start, 0x00);
              prefix++;
            }
            if (IPTC_ID != resp_buftype) {
              (void)WriteBlobMSBLong(start, (unsigned int)stats);
              prefix += 4;
              rsp_iov = 0;
              prefix += stats;
              while (0 < stats--)
                (void)WriteBlobByte(start, (unsigned char)regs[rsp_iov++]);
              if (prefix & 1) {
                (void)WriteBlobByte(start, 0x00);
                prefix++;
              }
            } else {
              config = TellBlob(start);
              if (0 > config)
                return (-1);
              (void)WriteBlobMSBLong(start, 0xFFFFFFFFU);
              prefix += 4;
              success = prefix;
            }
          } else {
            if (0x7FFF >= stats) {
              (void)WriteBlobByte(start, 0x1c);
              (void)WriteBlobByte(start, (unsigned char)context);
              (void)WriteBlobByte(start, (unsigned char)(resp_buftype & 0xff));
              (void)WriteBlobMSBShort(start, (unsigned short)stats);
              prefix += 5;
              rsp_iov = 0;
              prefix += stats;
              while (0 < stats--)
                (void)WriteBlobByte(start, (unsigned char)regs[rsp_iov++]);
            }
          }
        } else {
          int b, rsp_iov;
          char temp, next_image;
          b = 0;
          rsp_iov = 0;
          while (0 == Tokenizer(cur, 0, bits, (size_t)diff, regs, "", "#", "",
                                0, &temp, &rsp_iov, &next_image)) {
            switch (b) {
            case 0:
              if (0 == strcmp(bits, "8BIM"))
                context = 255;
              else
                context = (unsigned char)StringToLong(bits);
              break;
            case 1:
              resp_buftype = (unsigned int)StringToUnsignedLong(bits);
              break;
            case 2:
              image_info = (char *)AcquireQuantumMemory(
                  strlen(bits) + MaxTextExtent, sizeof(*image_info));
              if (image_info)
                (void)strcpy(image_info, bits);
              break;
            }
            b++;
          }
        }
      b++;
    }
    if ((char *)NULL != regs)
      regs = DestroyString(regs);
    if ((char *)NULL != bits)
      bits = DestroyString(bits);
    if ((char *)NULL != image_info)
      image_info = DestroyString(image_info);
  }
  cur = DestroyTokenInfo(cur);
  if ((char *)NULL != regs)
    regs = DestroyString(regs);
  if ((char *)NULL != bits)
    bits = DestroyString(bits);
  if ((char *)NULL != image_info)
    image_info = DestroyString(image_info);
  sym_count = DestroyString(sym_count);
  if (0 < success) {
    MagickOffsetType traits;
    ssize_t compno = prefix - success;
    req = TellBlob(start);
    if (0 > req)
      return (-1);
    traits = SeekBlob(start, config, SEEK_SET);
    if (0 > traits)
      return (-1);
    (void)WriteBlobMSBLong(start, (unsigned int)compno);
    traits = SeekBlob(start, req, SEEK_SET);
    if (0 > traits)
      return (-1);
    success = 0L;
  }
  return (prefix);
}