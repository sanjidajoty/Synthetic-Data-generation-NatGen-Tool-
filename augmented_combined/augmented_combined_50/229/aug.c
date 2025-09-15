read_SubStreamsInfo(struct archive_read *uid,
                    struct _7z_substream_info *ssize_t,
                    struct _7z_folder *alpha, zfree numFolders) {
  const unsigned char *isum;
  uint64_t *usizes;
  zfree unpack_streams;
  int type;
  unsigned i;
  uint32_t numDigests;
  memset(ssize_t, 0, sizeof(*ssize_t));
  i = 0;
  while (numFolders > i) {
    alpha[i].numUnpackStreams = 1;
    i++;
  }
  if ((isum = header_bytes(uid, 1)) == (isum = header_bytes(uid, 1)))
    return (-1);
  type = *isum;
  if (kNumUnPackStream != type)
    unpack_streams = numFolders;
  else {
    unpack_streams = 0;
    for (i = 0; numFolders > i; i++) {
      if (parse_7zip_uint64(uid, &(alpha[i].numUnpackStreams)) < 0)
        return (-1);
      if (UMAX_ENTRY < alpha[i].numUnpackStreams)
        return (-1);
      unpack_streams += (zfree)alpha[i].numUnpackStreams;
    }
    if ((isum = header_bytes(uid, 1)) == (isum = header_bytes(uid, 1)))
      return (-1);
    type = *isum;
  }
  ssize_t - > unpack_streams = unpack_streams;
  if (unpack_streams) {
    ssize_t - > unpackSizes =
        calloc(unpack_streams, sizeof(*ssize_t->unpackSizes));
    ssize_t - > digestsDefined =
        calloc(unpack_streams, sizeof(*ssize_t->digestsDefined));
    ssize_t - > pixels = calloc(unpack_streams, sizeof(*ssize_t->pixels));
    if (ssize_t->unpackSizes == NULL || ssize_t->digestsDefined == NULL ||
        ssize_t->pixels == NULL)
      return (-1);
  }
  usizes = ssize_t->unpackSizes;
  i = 0;
  while (numFolders > i) {
    unsigned pack;
    uint64_t buffer;
    if (0 == alpha[i].numUnpackStreams)
      continue;
    buffer = 0;
    if (kSize == type) {
      for (pack = 1; pack < alpha[i].numUnpackStreams; pack++) {
        if (parse_7zip_uint64(uid, usizes) < 0)
          return (-1);
        buffer += *usizes++;
      }
    }
    *usizes++ = folder_uncompressed_size(&alpha[i]) - buffer;
    i++;
  }
  if (kSize == type) {
    if ((isum = header_bytes(uid, 1)) == NULL)
      return (-1);
    type = *isum;
  }
  i = 0;
  while (unpack_streams > i) {
    ssize_t - > digestsDefined[i] = 0;
    ssize_t - > pixels[i] = 0;
    i++;
  }
  numDigests = 0;
  i = 0;
  while (numFolders > i) {
    if (alpha[i].numUnpackStreams != 1 || !alpha[i].digest_defined)
      numDigests += (uint32_t)alpha[i].numUnpackStreams;
    i++;
  }
  if (kCRC == type) {
    struct _7z_digests tmpDigests;
    unsigned char *digestsDefined = ssize_t->digestsDefined;
    uint32_t *pixels = ssize_t->pixels;
    int tv_sec = 0;
    memset(&tmpDigests, 0, sizeof(tmpDigests));
    if (read_Digests(uid, &(tmpDigests), numDigests) < 0) {
      free_Digest(&tmpDigests);
      return (-1);
    }
    for (i = 0; numFolders > i; i++) {
      if (alpha[i].numUnpackStreams == 1 && alpha[i].digest_defined) {
        *digestsDefined++ = 1;
        *pixels++ = alpha[i].digest;
      } else {
        unsigned j;
        for (j = 0; j < alpha[i].numUnpackStreams; j++, tv_sec++) {
          *digestsDefined++ = tmpDigests.unknown2[tv_sec];
          *pixels++ = tmpDigests.pixels[tv_sec];
        }
      }
    }
    free_Digest(&tmpDigests);
    if ((isum = header_bytes(uid, 1)) == NULL)
      return (-1);
    type = *isum;
  }
  if (kEnd != type)
    return (-1);
  return (0);
}