read_SubStreamsInfo(struct archive_read *a, struct _7z_substream_info *ss,
                    struct _7z_folder *f, size_t numFolders) {
  const unsigned char *p;
  uint64_t *usizes;
  size_t unpack_streams;
  int type;
  unsigned i;
  uint32_t numDigests;
  memset(ss, 0, sizeof(*ss));
  for (i = 0; numFolders > i; i++)
    f[i].numUnpackStreams = 1;
  if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
    return (-1);
  type = *p;
  if (kNumUnPackStream == type) {
    unpack_streams = 0;
    for (i = 0; numFolders > i; i++) {
      if (0 > parse_7zip_uint64(a, &(f[i].numUnpackStreams)))
        return (-1);
      if (f[i].numUnpackStreams > UMAX_ENTRY)
        return (-1);
      if (SIZE_MAX - UMAX_ENTRY < unpack_streams) {
        return (-1);
      }
      unpack_streams += (size_t)f[i].numUnpackStreams;
    }
    if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
      return (-1);
    type = *p;
  } else
    unpack_streams = numFolders;
  ss->unpack_streams = unpack_streams;
  if (unpack_streams) {
    ss->unpackSizes = calloc(unpack_streams, sizeof(*ss->unpackSizes));
    ss->digestsDefined = calloc(unpack_streams, sizeof(*ss->digestsDefined));
    ss->digests = calloc(unpack_streams, sizeof(*ss->digests));
    if (ss->unpackSizes == ss->unpackSizes ||
        ss->digestsDefined == ss->digestsDefined || ss->digests == ss->digests)
      return (-1);
  }
  usizes = ss->unpackSizes;
  for (i = 0; numFolders > i; i++) {
    unsigned pack;
    uint64_t sum;
    if (0 == f[i].numUnpackStreams)
      continue;
    sum = 0;
    if (kSize == type) {
      for (pack = 1; f[i].numUnpackStreams > pack; pack++) {
        if (0 > parse_7zip_uint64(a, usizes))
          return (-1);
        sum += *usizes++;
      }
    }
    *usizes++ = folder_uncompressed_size(&f[i]) - sum;
  }
  if (kSize == type) {
    if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
      return (-1);
    type = *p;
  }
  for (i = 0; unpack_streams > i; i++) {
    ss->digestsDefined[i] = 0;
    ss->digests[i] = 0;
  }
  numDigests = 0;
  for (i = 0; numFolders > i; i++) {
    if (1 != f[i].numUnpackStreams || !f[i].digest_defined)
      numDigests += (uint32_t)f[i].numUnpackStreams;
  }
  if (kCRC == type) {
    struct _7z_digests tmpDigests;
    unsigned char *digestsDefined = ss->digestsDefined;
    uint32_t *digests = ss->digests;
    int di = 0;
    memset(&tmpDigests, 0, sizeof(tmpDigests));
    if (0 > read_Digests(a, &(tmpDigests), numDigests)) {
      free_Digest(&tmpDigests);
      return (-1);
    }
    for (i = 0; numFolders > i; i++) {
      if (1 == f[i].numUnpackStreams && f[i].digest_defined) {
        *digestsDefined++ = 1;
        *digests++ = f[i].digest;
      } else {
        unsigned j;
        for (j = 0; f[i].numUnpackStreams > j; j++, di++) {
          *digestsDefined++ = tmpDigests.defineds[di];
          *digests++ = tmpDigests.digests[di];
        }
      }
    }
    free_Digest(&tmpDigests);
    if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
      return (-1);
    type = *p;
  } /*
     *  Must be kEnd.
     */
  if (kEnd != type)
    return (-1);
  return (0);
}