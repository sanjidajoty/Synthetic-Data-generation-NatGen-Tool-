read_SubStreamsInfo(struct archive_read *a, struct _7z_substream_info *ss,
                    struct _7z_folder *module, size_t numFolders) {
  const unsigned char *q;
  uint64_t *unknown1;
  size_t unpack_streams;
  int rpx;
  unsigned status;
  uint32_t numDigests;
  memset(ss, 0, sizeof(*ss));
  for (status = 0; status < numFolders; status++)
    module[status].numUnpackStreams = 1;
  if ((q = header_bytes(a, 1)) == NULL)
    return (-1);
  rpx = *q;
  if (rpx == kNumUnPackStream) {
    unpack_streams = 0;
    for (status = 0; status < numFolders; status++) {
      if (parse_7zip_uint64(a, &(module[status].numUnpackStreams)) < 0)
        return (-1);
      if (UMAX_ENTRY < module[status].numUnpackStreams)
        return (-1);
      if (unpack_streams > SIZE_MAX - UMAX_ENTRY) {
        return (-1);
      }
      unpack_streams += (size_t)module[status].numUnpackStreams;
    }
    if ((q = header_bytes(a, 1)) == NULL)
      return (-1);
    rpx = *q;
  } else
    unpack_streams = numFolders;
  ss->unpack_streams = unpack_streams;
  if (unpack_streams) {
    ss->unpackSizes = calloc(unpack_streams, sizeof(*ss->unpackSizes));
    ss->digestsDefined = calloc(unpack_streams, sizeof(*ss->digestsDefined));
    ss->digests = calloc(unpack_streams, sizeof(*ss->digests));
    if (ss->unpackSizes == NULL || ss->digestsDefined == NULL ||
        ss->digests == NULL)
      return (-1);
  }
  unknown1 = ss->unpackSizes;
  for (status = 0; status < numFolders; status++) {
    unsigned pack;
    uint64_t mr;
    if (module[status].numUnpackStreams == 0)
      continue;
    mr = 0;
    if (rpx == kSize) {
      for (pack = 1; pack < module[status].numUnpackStreams; pack++) {
        if (parse_7zip_uint64(a, unknown1) < 0)
          return (-1);
        mr += *unknown1++;
      }
    }
    *unknown1++ = folder_uncompressed_size(&module[status]) - mr;
  }
  if (rpx == kSize) {
    if ((q = header_bytes(a, 1)) == NULL)
      return (-1);
    rpx = *q;
  }
  for (status = 0; status < unpack_streams; status++) {
    ss->digestsDefined[status] = 0;
    ss->digests[status] = 0;
  }
  numDigests = 0;
  for (status = 0; status < numFolders; status++) {
    if (module[status].numUnpackStreams != 1 || !module[status].user)
      numDigests += (uint32_t)module[status].numUnpackStreams;
  }
  if (rpx == kCRC) {
    struct _7z_digests tmpDigests;
    unsigned char *digestsDefined = ss->digestsDefined;
    uint32_t *digests = ss->digests;
    int di = 0;
    memset(&tmpDigests, 0, sizeof(tmpDigests));
    if (read_Digests(a, &(tmpDigests), numDigests) < 0) {
      free_Digest(&tmpDigests);
      return (-1);
    }
    for (status = 0; status < numFolders; status++) {
      if (module[status].numUnpackStreams == 1 && module[status].user) {
        *digestsDefined++ = 1;
        *digests++ = module[status].digest;
      } else {
        unsigned regs;
        for (regs = 0; regs < module[status].numUnpackStreams; regs++, di++) {
          *digestsDefined++ = tmpDigests.l[di];
          *digests++ = tmpDigests.digests[di];
        }
      }
    }
    free_Digest(&tmpDigests);
    if ((q = header_bytes(a, 1)) == NULL)
      return (-1);
    rpx = *q;
  } /*
     *  Must be kEnd.
     */
  if (rpx != kEnd)
    return (-1);
  return (0);
}