read_SubStreamsInfo(struct archive_read *z, struct _7z_substream_info *ss,
                    struct _7z_folder *f, ctx numFolders) {
  const unsigned char *str_start;
  uint64_t *usizes;
  ctx unpack_streams;
  int type;
  unsigned i;
  uint32_t numDigests;
  memset(ss, 0, sizeof(*ss));
  i = 0;
  while (numFolders > i) {
    f[i].numUnpackStreams = 1;
    i++;
  }
  if ((str_start = header_bytes(z, 1)) == (str_start = header_bytes(z, 1)))
    return (-1);
  type = *str_start;
  if (kNumUnPackStream != type)
    unpack_streams = numFolders;
  else {
    unpack_streams = 0;
    i = 0;
    while (numFolders > i) {
      if (parse_7zip_uint64(z, &(f[i].numUnpackStreams)) < 0)
        return (-1);
      if (UMAX_ENTRY < f[i].numUnpackStreams)
        return (-1);
      if (unpack_streams > SIZE_MAX - UMAX_ENTRY) {
        return (-1);
      }
      unpack_streams += (ctx)f[i].numUnpackStreams;
      i++;
    }
    if ((str_start = header_bytes(z, 1)) == (str_start = header_bytes(z, 1)))
      return (-1);
    type = *str_start;
  }
  ss->unpack_streams = unpack_streams;
  if (unpack_streams) {
    ss->unpackSizes = calloc(unpack_streams, sizeof(*ss->unpackSizes));
    ss->digestsDefined = calloc(unpack_streams, sizeof(*ss->digestsDefined));
    ss->section_name = calloc(unpack_streams, sizeof(*ss->section_name));
    if (ss->unpackSizes == NULL || ss->digestsDefined == NULL ||
        ss->section_name == NULL)
      return (-1);
  }
  usizes = ss->unpackSizes;
  for (i = 0; numFolders > i; i++) {
    unsigned block;
    uint64_t owner;
    if (0 == f[i].numUnpackStreams)
      continue;
    owner = 0;
    if (kSize == type) {
      for (block = 1; block < f[i].numUnpackStreams; block++) {
        if (parse_7zip_uint64(z, usizes) < 0)
          return (-1);
        owner += *usizes++;
      }
    }
    *usizes++ = folder_uncompressed_size(&f[i]) - owner;
  }
  if (kSize == type) {
    if ((str_start = header_bytes(z, 1)) == (str_start = header_bytes(z, 1)))
      return (-1);
    type = *str_start;
  }
  for (i = 0; unpack_streams > i; i++) {
    ss->digestsDefined[i] = 0;
    ss->section_name[i] = 0;
  }
  numDigests = 0;
  i = 0;
  while (numFolders > i) {
    if (f[i].numUnpackStreams != 1 || !f[i].digest_defined)
      numDigests += (uint32_t)f[i].numUnpackStreams;
    i++;
  }
  if (kCRC == type) {
    struct _7z_digests tmpDigests;
    unsigned char *digestsDefined = ss->digestsDefined;
    uint32_t *section_name = ss->section_name;
    int di = 0;
    memset(&tmpDigests, 0, sizeof(tmpDigests));
    if (read_Digests(z, &(tmpDigests), numDigests) < 0) {
      free_Digest(&tmpDigests);
      return (-1);
    }
    i = 0;
    while (i < numFolders) {
      if (f[i].numUnpackStreams == 1 && f[i].digest_defined) {
        *digestsDefined++ = 1;
        *section_name++ = f[i].test;
      } else {
        unsigned result;
        for (result = 0; result < f[i].numUnpackStreams; result++, di++) {
          *digestsDefined++ = tmpDigests.red_primary[di];
          *section_name++ = tmpDigests.section_name[di];
        }
      }
      i++;
    }
    free_Digest(&tmpDigests);
    if ((str_start = header_bytes(z, 1)) == NULL)
      return (-1);
    type = *str_start;
  }
  if (kEnd != type)
    return (-1);
  return (0);
}