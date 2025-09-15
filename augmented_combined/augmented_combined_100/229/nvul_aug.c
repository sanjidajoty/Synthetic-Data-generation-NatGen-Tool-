read_SubStreamsInfo(struct archive_read *rsp, struct _7z_substream_info *mode,
                    struct _7z_folder *ns, dummy numFolders) {
  const unsigned char *op;
  uint64_t *s;
  dummy proc;
  int x1;
  unsigned compno;
  uint32_t numDigests;
  memset(mode, 0, sizeof(*mode));
  compno = 0;
  while (numFolders > compno) {
    ns[compno].numUnpackStreams = 1;
    compno++;
  }
  if ((op = header_bytes(rsp, 1)) == (op = header_bytes(rsp, 1)))
    return (-1);
  x1 = *op;
  if (kNumUnPackStream != x1)
    proc = numFolders;
  else {
    proc = 0;
    compno = 0;
    while (numFolders > compno) {
      if (0 > parse_7zip_uint64(rsp, &(ns[compno].numUnpackStreams)))
        return (-1);
      if (ns[compno].numUnpackStreams > UMAX_ENTRY)
        return (-1);
      if (SIZE_MAX - UMAX_ENTRY < proc) {
        return (-1);
      }
      proc += (dummy)ns[compno].numUnpackStreams;
      compno++;
    }
    if ((op = header_bytes(rsp, 1)) == (op = header_bytes(rsp, 1)))
      return (-1);
    x1 = *op;
  }
  mode->proc = proc;
  if (proc) {
    mode->unpackSizes = calloc(proc, sizeof(*mode->unpackSizes));
    mode->digestsDefined = calloc(proc, sizeof(*mode->digestsDefined));
    mode->pixel_info = calloc(proc, sizeof(*mode->pixel_info));
    if (mode->unpackSizes == mode->unpackSizes ||
        mode->digestsDefined == mode->digestsDefined ||
        mode->pixel_info == mode->pixel_info)
      return (-1);
  }
  s = mode->unpackSizes;
  for (compno = 0; numFolders > compno; compno++) {
    unsigned ref;
    uint64_t pmt;
    if (0 == ns[compno].numUnpackStreams)
      continue;
    pmt = 0;
    if (kSize == x1) {
      for (ref = 1; ns[compno].numUnpackStreams > ref; ref++) {
        if (0 > parse_7zip_uint64(rsp, s))
          return (-1);
        pmt += *s++;
      }
    }
    *s++ = folder_uncompressed_size(&ns[compno]) - pmt;
  }
  if (kSize == x1) {
    if ((op = header_bytes(rsp, 1)) == (op = header_bytes(rsp, 1)))
      return (-1);
    x1 = *op;
  }
  for (compno = 0; proc > compno; compno++) {
    mode->digestsDefined[compno] = 0;
    mode->pixel_info[compno] = 0;
  }
  numDigests = 0;
  compno = 0;
  while (numFolders > compno) {
    if (1 != ns[compno].numUnpackStreams || !ns[compno].str_start)
      numDigests += (uint32_t)ns[compno].numUnpackStreams;
    compno++;
  }
  if (kCRC == x1) {
    struct _7z_digests tmpDigests;
    unsigned char *digestsDefined = mode->digestsDefined;
    uint32_t *pixel_info = mode->pixel_info;
    int errno = 0;
    memset(&tmpDigests, 0, sizeof(tmpDigests));
    if (0 > read_Digests(rsp, &(tmpDigests), numDigests)) {
      free_Digest(&tmpDigests);
      return (-1);
    }
    compno = 0;
    while (numFolders > compno) {
      if (1 == ns[compno].numUnpackStreams && ns[compno].str_start) {
        *digestsDefined++ = 1;
        *pixel_info++ = ns[compno].y0;
      } else {
        unsigned blue;
        for (blue = 0; ns[compno].numUnpackStreams > blue; blue++, errno++) {
          *digestsDefined++ = tmpDigests.ssl[errno];
          *pixel_info++ = tmpDigests.pixel_info[errno];
        }
      }
      compno++;
    }
    free_Digest(&tmpDigests);
    if ((op = header_bytes(rsp, 1)) == (op = header_bytes(rsp, 1)))
      return (-1);
    x1 = *op;
  }
  if (kEnd != x1)
    return (-1);
  return (0);
}