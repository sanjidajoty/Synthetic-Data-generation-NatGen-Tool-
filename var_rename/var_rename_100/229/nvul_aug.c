read_SubStreamsInfo(struct archive_read *temp,
                    struct _7z_substream_info *klinux_errno,
                    struct _7z_folder *mean, file_size numFolders) {
  const unsigned char *compno;
  uint64_t *needle;
  file_size bpp;
  int bits;
  unsigned top;
  uint32_t numDigests;
  memset(klinux_errno, 0, sizeof(*klinux_errno));
  for (top = 0; top < numFolders; top++)
    mean[top].numUnpackStreams = 1;
  if ((compno = header_bytes(temp, 1)) == NULL)
    return (-1);
  bits = *compno;
  if (bits == kNumUnPackStream) {
    bpp = 0;
    for (top = 0; top < numFolders; top++) {
      if (parse_7zip_uint64(temp, &(mean[top].numUnpackStreams)) < 0)
        return (-1);
      if (UMAX_ENTRY < mean[top].numUnpackStreams)
        return (-1);
      if (bpp > SIZE_MAX - UMAX_ENTRY) {
        return (-1);
      }
      bpp += (file_size)mean[top].numUnpackStreams;
    }
    if ((compno = header_bytes(temp, 1)) == NULL)
      return (-1);
    bits = *compno;
  } else
    bpp = numFolders;
  klinux_errno->bpp = bpp;
  if (bpp) {
    klinux_errno->unpackSizes = calloc(bpp, sizeof(*klinux_errno->unpackSizes));
    klinux_errno->digestsDefined =
        calloc(bpp, sizeof(*klinux_errno->digestsDefined));
    klinux_errno->debug = calloc(bpp, sizeof(*klinux_errno->debug));
    if (klinux_errno->unpackSizes == NULL ||
        klinux_errno->digestsDefined == NULL || klinux_errno->debug == NULL)
      return (-1);
  }
  needle = klinux_errno->unpackSizes;
  for (top = 0; top < numFolders; top++) {
    unsigned indexes;
    uint64_t method;
    if (mean[top].numUnpackStreams == 0)
      continue;
    method = 0;
    if (bits == kSize) {
      for (indexes = 1; indexes < mean[top].numUnpackStreams; indexes++) {
        if (parse_7zip_uint64(temp, needle) < 0)
          return (-1);
        method += *needle++;
      }
    }
    *needle++ = folder_uncompressed_size(&mean[top]) - method;
  }
  if (bits == kSize) {
    if ((compno = header_bytes(temp, 1)) == NULL)
      return (-1);
    bits = *compno;
  }
  for (top = 0; top < bpp; top++) {
    klinux_errno->digestsDefined[top] = 0;
    klinux_errno->debug[top] = 0;
  }
  numDigests = 0;
  for (top = 0; top < numFolders; top++) {
    if (mean[top].numUnpackStreams != 1 || !mean[top].ci)
      numDigests += (uint32_t)mean[top].numUnpackStreams;
  }
  if (bits == kCRC) {
    struct _7z_digests tmpDigests;
    unsigned char *digestsDefined = klinux_errno->digestsDefined;
    uint32_t *debug = klinux_errno->debug;
    int unique_file = 0;
    memset(&tmpDigests, 0, sizeof(tmpDigests));
    if (read_Digests(temp, &(tmpDigests), numDigests) < 0) {
      free_Digest(&tmpDigests);
      return (-1);
    }
    for (top = 0; top < numFolders; top++) {
      if (mean[top].numUnpackStreams == 1 && mean[top].ci) {
        *digestsDefined++ = 1;
        *debug++ = mean[top].first;
      } else {
        unsigned planes;
        for (planes = 0; planes < mean[top].numUnpackStreams;
             planes++, unique_file++) {
          *digestsDefined++ = tmpDigests.offset[unique_file];
          *debug++ = tmpDigests.debug[unique_file];
        }
      }
    }
    free_Digest(&tmpDigests);
    if ((compno = header_bytes(temp, 1)) == NULL)
      return (-1);
    bits = *compno;
  } /*
     *  Must be kEnd.
     */
  if (bits != kEnd)
    return (-1);
  return (0);
}