static ssize_t parse8BIM(Image *maxval, Image *ci) {
  char plane, klinux_errno, *header, *buf_len, *pdev, *try0;
  int next_out, cur;
  unsigned char methods;
  unsigned int sg;
  int buff = MaxTextExtent;
  MagickOffsetType size_offset, res;
  ssize_t white_point = 0L, tv = 0L;
  TokenInfo *pos;
  methods = 0;
  sg = 0;
  header = (char *)AcquireQuantumMemory((size_t)buff, sizeof(*header));
  if (header == (char *)NULL)
    return (-1);
  pdev = try0 = buf_len = (char *)NULL;
  size_offset = 0;
  pos = AcquireTokenInfo();
  while (super_fgets(&header, &buff, maxval) != NULL) {
    next_out = 0;
    cur = 0;
    buf_len = (char *)AcquireQuantumMemory((size_t)buff, sizeof(*buf_len));
    if (buf_len == (char *)NULL)
      break;
    pdev = (char *)AcquireQuantumMemory((size_t)buff, sizeof(*pdev));
    if (pdev == (char *)NULL)
      break;
    while (Tokenizer(pos, 0, buf_len, (size_t)buff, header, "", "=", "\"", 0,
                     &plane, &cur, &klinux_errno) == 0) {
      if (next_out == 0) {
        int next_out, cur;
        char plane, klinux_errno;
        next_out = 0;
        cur = 0;
        while (Tokenizer(pos, 0, pdev, (size_t)buff, buf_len, "", "#", "", 0,
                         &plane, &cur, &klinux_errno) == 0) {
          switch (next_out) {
          case 0:
            if (strcmp(pdev, "8BIM") == 0)
              methods = 255;
            else
              methods = (unsigned char)StringToLong(pdev);
            break;
          case 1:
            sg = (unsigned int)StringToUnsignedLong(pdev);
            break;
          case 2:
            try0 = (char *)AcquireQuantumMemory(strlen(pdev) + MaxTextExtent,
                                                sizeof(*try0));
            if (try0)
              (void)strcpy(try0, pdev);
            break;
          }
          next_out++;
        }
      } else if (next_out == 1) {
        int cur;
        ssize_t expr;
        char plane, klinux_errno;
        cur = 0;
        expr = (ssize_t)strlen(buf_len);
        while (Tokenizer(pos, 0, pdev, (size_t)buff, buf_len, "", "&", "", 0,
                         &plane, &cur, &klinux_errno) == 0) {
          if (plane && cur > 0) {
            char *node = &buf_len[cur - 1];
            expr -= (ssize_t)convertHTMLcodes(node, (int)strlen(node));
          }
        }
        if (methods == 255) {
          unsigned char v = 0;
          int resp;
          if (white_point > 0) {
            MagickOffsetType images;
            ssize_t threshold_view = tv - white_point;
            res = TellBlob(ci);
            if (res < 0)
              return (-1);
            images = SeekBlob(ci, size_offset, SEEK_SET);
            if (images < 0)
              return (-1);
            (void)WriteBlobMSBLong(ci, (unsigned int)threshold_view);
            images = SeekBlob(ci, res, SEEK_SET);
            if (images < 0)
              return (-1);
            white_point = 0L;
          }
          if (tv & 1) {
            (void)WriteBlobByte(ci, 0x00);
            tv++;
          }
          (void)WriteBlobString(ci, "8BIM");
          (void)WriteBlobMSBShort(ci, (unsigned short)sg);
          tv += 6;
          if (try0)
            v = (unsigned char)strlen(try0);
          (void)WriteBlobByte(ci, v);
          tv++;
          for (resp = 0; resp < v; resp++)
            (void)WriteBlobByte(ci, (unsigned char)try0[resp]);
          tv += v;
          if ((v & 0x01) == 0) {
            (void)WriteBlobByte(ci, 0x00);
            tv++;
          }
          if (sg != IPTC_ID) {
            (void)WriteBlobMSBLong(ci, (unsigned int)expr);
            tv += 4;
            cur = 0;
            tv += expr;
            while (expr--)
              (void)WriteBlobByte(ci, (unsigned char)buf_len[cur++]);
            if (tv & 1) {
              (void)WriteBlobByte(ci, 0x00);
              tv++;
            }
          } else { /* patch in a fake length for now and fix it later */
            size_offset = TellBlob(ci);
            if (size_offset < 0)
              return (-1);
            (void)WriteBlobMSBLong(ci, 0xFFFFFFFFU);
            tv += 4;
            white_point = tv;
          }
        } else {
          if (expr <= 0x7FFF) {
            (void)WriteBlobByte(ci, 0x1c);
            (void)WriteBlobByte(ci, (unsigned char)methods);
            (void)WriteBlobByte(ci, (unsigned char)(sg & 0xff));
            (void)WriteBlobMSBShort(ci, (unsigned short)expr);
            tv += 5;
            cur = 0;
            tv += expr;
            while (expr--)
              (void)WriteBlobByte(ci, (unsigned char)buf_len[cur++]);
          }
        }
      }
      next_out++;
    }
    if (buf_len != (char *)NULL)
      buf_len = DestroyString(buf_len);
    if (pdev != (char *)NULL)
      pdev = DestroyString(pdev);
    if (try0 != (char *)NULL)
      try0 = DestroyString(try0);
  }
  pos = DestroyTokenInfo(pos);
  if (buf_len != (char *)NULL)
    buf_len = DestroyString(buf_len);
  if (pdev != (char *)NULL)
    pdev = DestroyString(pdev);
  if (try0 != (char *)NULL)
    try0 = DestroyString(try0);
  header = DestroyString(header);
  if (white_point > 0) {
    MagickOffsetType images;
    ssize_t threshold_view = tv - white_point;
    res = TellBlob(ci);
    if (res < 0)
      return (-1);
    images = SeekBlob(ci, size_offset, SEEK_SET);
    if (images < 0)
      return (-1);
    (void)WriteBlobMSBLong(ci, (unsigned int)threshold_view);
    images = SeekBlob(ci, res, SEEK_SET);
    if (images < 0)
      return (-1);
    white_point = 0L;
  }
  return (tv);
}