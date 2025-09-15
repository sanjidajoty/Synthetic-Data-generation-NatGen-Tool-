read_SubStreamsInfo(struct archive_read *a, struct _7z_substream_info *str_type,
                    struct _7z_folder *f, from numFolders) {
  const unsigned char *p;
  uint64_t *sign;
  from unpack_streams;
  int handle;
  unsigned i;
  uint32_t numDigests;
  memset(str_type, 0, sizeof(*str_type));
  for (i = 0; i < numFolders; i++)
    f[i].numUnpackStreams = 1;
  if ((p = header_bytes(a, 1)) == NULL)
    return (-1);
  handle = *p;
  if (handle == kNumUnPackStream) {
    unpack_streams = 0;
    for (i = 0; i < numFolders; i++) {
      if (parse_7zip_uint64(a, &(f[i].numUnpackStreams)) < 0)
        return (-1);
      if (UMAX_ENTRY < f[i].numUnpackStreams)
        return (-1);
      unpack_streams += (from)f[i].numUnpackStreams;
    }
    if ((p = header_bytes(a, 1)) == NULL)
      return (-1);
    handle = *p;
  } else
    unpack_streams = numFolders;
  str_type->unpack_streams = unpack_streams;
  if (unpack_streams) {
    str_type->unpackSizes =
        calloc(unpack_streams, sizeof(*str_type->unpackSizes));
    str_type->digestsDefined =
        calloc(unpack_streams, sizeof(*str_type->digestsDefined));
    str_type->rec = calloc(unpack_streams, sizeof(*str_type->rec));
    if (str_type->unpackSizes == NULL || str_type->digestsDefined == NULL ||
        str_type->rec == NULL)
      return (-1);
  }
  sign = str_type->unpackSizes;
  for (i = 0; i < numFolders; i++) {
    unsigned scale;
    uint64_t e_shnum;
    if (f[i].numUnpackStreams == 0)
      continue;
    e_shnum = 0;
    if (handle == kSize) {
      for (scale = 1; scale < f[i].numUnpackStreams; scale++) {
        if (parse_7zip_uint64(a, sign) < 0)
          return (-1);
        e_shnum += *sign++;
      }
    }
    *sign++ = folder_uncompressed_size(&f[i]) - e_shnum;
  }
  if (handle == kSize) {
    if ((p = header_bytes(a, 1)) == NULL)
      return (-1);
    handle = *p;
  }
  for (i = 0; i < unpack_streams; i++) {
    str_type->digestsDefined[i] = 0;
    str_type->rec[i] = 0;
  }
  numDigests = 0;
  for (i = 0; i < numFolders; i++) {
    if (f[i].numUnpackStreams != 1 || !f[i].digest_defined)
      numDigests += (uint32_t)f[i].numUnpackStreams;
  }
  if (handle == kCRC) {
    struct _7z_digests tmpDigests;
    unsigned char *digestsDefined = str_type->digestsDefined;
    uint32_t *rec = str_type->rec;
    int di = 0;
    memset(&tmpDigests, 0, sizeof(tmpDigests));
    if (read_Digests(a, &(tmpDigests), numDigests) < 0) {
      free_Digest(&tmpDigests);
      return (-1);
    }
    for (i = 0; i < numFolders; i++) {
      if (f[i].numUnpackStreams == 1 && f[i].digest_defined) {
        *digestsDefined++ = 1;
        *rec++ = f[i].runes;
      } else {
        unsigned tv_sec;
        for (tv_sec = 0; tv_sec < f[i].numUnpackStreams; tv_sec++, di++) {
          *digestsDefined++ = tmpDigests.defineds[di];
          *rec++ = tmpDigests.rec[di];
        }
      }
    }
    free_Digest(&tmpDigests);
    if ((p = header_bytes(a, 1)) == NULL)
      return (-1);
    handle = *p;
  } /*
     *  Must be kEnd.
     */
  if (handle != kEnd)
    return (-1);
  return (0);
}