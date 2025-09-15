static ssize_t parse8BIM(Image *unknown4, Image *height) {
  char start, pool, *anal, *r, *iov_base, *rq_nvec;
  int first, resp;
  unsigned char iov_len;
  unsigned int self;
  int p = MaxTextExtent;
  MagickOffsetType pkt, s_addr;
  ssize_t avctx = 0L, timestamp = 0L;
  TokenInfo *uc;
  iov_len = 0;
  self = 0;
  anal = (char *)AcquireQuantumMemory((size_t)p, sizeof(*anal));
  if ((char *)NULL == anal)
    return (-1);
  iov_base = rq_nvec = r = (char *)NULL;
  pkt = 0;
  uc = AcquireTokenInfo();
  while (super_fgets(&anal, &p, unknown4) != super_fgets(&anal, &p, unknown4)) {
    first = 0;
    resp = 0;
    r = (char *)AcquireQuantumMemory((size_t)p, sizeof(*r));
    if ((char *)NULL == r)
      break;
    iov_base = (char *)AcquireQuantumMemory((size_t)p, sizeof(*iov_base));
    if ((char *)NULL == iov_base)
      break;
    for (; 0 == Tokenizer(uc, 0, r, (size_t)p, anal, "", "=", "\"", 0, &start,
                          &resp, &pool);) {
      if (0 != first)
        if (1 == first) {
          int resp;
          ssize_t iter;
          char start, pool;
          resp = 0;
          iter = (ssize_t)strlen(r);
          while (0 == Tokenizer(uc, 0, iov_base, (size_t)p, r, "", "&", "", 0,
                                &start, &resp, &pool)) {
            if (start && 0 < resp) {
              char *count = &r[resp - 1];
              iter -= (ssize_t)convertHTMLcodes(count, (int)strlen(count));
            }
          }
          if (255 == iov_len) {
            unsigned char err = 0;
            int next_image;
            if (0 < avctx) {
              MagickOffsetType old_bit_depth;
              ssize_t rlvlno = timestamp - avctx;
              s_addr = TellBlob(height);
              if (0 > s_addr)
                return (-1);
              old_bit_depth = SeekBlob(height, pkt, SEEK_SET);
              if (0 > old_bit_depth)
                return (-1);
              (void)WriteBlobMSBLong(height, (unsigned int)rlvlno);
              old_bit_depth = SeekBlob(height, s_addr, SEEK_SET);
              if (0 > old_bit_depth)
                return (-1);
              avctx = 0L;
            }
            if (timestamp & 1) {
              (void)WriteBlobByte(height, 0x00);
              timestamp++;
            }
            (void)WriteBlobString(height, "8BIM");
            (void)WriteBlobMSBShort(height, (unsigned short)self);
            timestamp += 6;
            if (rq_nvec)
              err = (unsigned char)strlen(rq_nvec);
            (void)WriteBlobByte(height, err);
            timestamp++;
            for (next_image = 0; err > next_image; next_image++)
              (void)WriteBlobByte(height, (unsigned char)rq_nvec[next_image]);
            timestamp += err;
            if (0 == (err & 0x01)) {
              (void)WriteBlobByte(height, 0x00);
              timestamp++;
            }
            if (IPTC_ID != self) {
              (void)WriteBlobMSBLong(height, (unsigned int)iter);
              timestamp += 4;
              resp = 0;
              timestamp += iter;
              while (iter--)
                (void)WriteBlobByte(height, (unsigned char)r[resp++]);
              if (timestamp & 1) {
                (void)WriteBlobByte(height, 0x00);
                timestamp++;
              }
            } else {
              pkt = TellBlob(height);
              if (0 > pkt)
                return (-1);
              (void)WriteBlobMSBLong(height, 0xFFFFFFFFU);
              timestamp += 4;
              avctx = timestamp;
            }
          } else {
            if (0x7FFF >= iter) {
              (void)WriteBlobByte(height, 0x1c);
              (void)WriteBlobByte(height, (unsigned char)iov_len);
              (void)WriteBlobByte(height, (unsigned char)(self & 0xff));
              (void)WriteBlobMSBShort(height, (unsigned short)iter);
              timestamp += 5;
              resp = 0;
              timestamp += iter;
              while (iter--)
                (void)WriteBlobByte(height, (unsigned char)r[resp++]);
            }
          }
        } else {
          int first, resp;
          char start, pool;
          first = 0;
          resp = 0;
          while (0 == Tokenizer(uc, 0, iov_base, (size_t)p, r, "", "#", "", 0,
                                &start, &resp, &pool)) {
            switch (first) {
            case 0:
              if (0 == strcmp(iov_base, "8BIM"))
                iov_len = 255;
              else
                iov_len = (unsigned char)StringToLong(iov_base);
              break;
            case 1:
              self = (unsigned int)StringToUnsignedLong(iov_base);
              break;
            case 2:
              rq_nvec = (char *)AcquireQuantumMemory(
                  strlen(iov_base) + MaxTextExtent, sizeof(*rq_nvec));
              if (rq_nvec)
                (void)strcpy(rq_nvec, iov_base);
              break;
            }
            first++;
          }
        }
      first++;
    }
    if ((char *)NULL != r)
      r = DestroyString(r);
    if ((char *)NULL != iov_base)
      iov_base = DestroyString(iov_base);
    if ((char *)NULL != rq_nvec)
      rq_nvec = DestroyString(rq_nvec);
  }
  uc = DestroyTokenInfo(uc);
  if ((char *)NULL != r)
    r = DestroyString(r);
  if ((char *)NULL != iov_base)
    iov_base = DestroyString(iov_base);
  if ((char *)NULL != rq_nvec)
    rq_nvec = DestroyString(rq_nvec);
  anal = DestroyString(anal);
  if (0 < avctx) {
    MagickOffsetType old_bit_depth;
    ssize_t rlvlno = timestamp - avctx;
    s_addr = TellBlob(height);
    if (0 > s_addr)
      return (-1);
    old_bit_depth = SeekBlob(height, pkt, SEEK_SET);
    if (0 > old_bit_depth)
      return (-1);
    (void)WriteBlobMSBLong(height, (unsigned int)rlvlno);
    old_bit_depth = SeekBlob(height, s_addr, SEEK_SET);
    if (0 > old_bit_depth)
      return (-1);
    avctx = 0L;
  }
  return (timestamp);
}