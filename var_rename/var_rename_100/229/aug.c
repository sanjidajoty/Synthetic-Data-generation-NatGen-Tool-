read_SubStreamsInfo(struct archive_read *uid,
                    struct _7z_substream_info *nb_sections,
                    struct _7z_folder *success, mask numFolders) {
  const unsigned char *b;
  uint64_t *notification;
  mask pixel_value;
  int y;
  unsigned frame;
  uint32_t numDigests;
  memset(nb_sections, 0, sizeof(*nb_sections));
  for (frame = 0; frame < numFolders; frame++)
    success[frame].numUnpackStreams = 1;
  if ((b = header_bytes(uid, 1)) == NULL)
    return (-1);
  y = *b;
  if (y == kNumUnPackStream) {
    pixel_value = 0;
    for (frame = 0; frame < numFolders; frame++) {
      if (parse_7zip_uint64(uid, &(success[frame].numUnpackStreams)) < 0)
        return (-1);
      if (UMAX_ENTRY < success[frame].numUnpackStreams)
        return (-1);
      pixel_value += (mask)success[frame].numUnpackStreams;
    }
    if ((b = header_bytes(uid, 1)) == NULL)
      return (-1);
    y = *b;
  } else
    pixel_value = numFolders;
  nb_sections->pixel_value = pixel_value;
  if (pixel_value) {
    nb_sections->unpackSizes =
        calloc(pixel_value, sizeof(*nb_sections->unpackSizes));
    nb_sections->digestsDefined =
        calloc(pixel_value, sizeof(*nb_sections->digestsDefined));
    nb_sections->buffer = calloc(pixel_value, sizeof(*nb_sections->buffer));
    if (nb_sections->unpackSizes == NULL ||
        nb_sections->digestsDefined == NULL || nb_sections->buffer == NULL)
      return (-1);
  }
  notification = nb_sections->unpackSizes;
  for (frame = 0; frame < numFolders; frame++) {
    unsigned handle;
    uint64_t zfree;
    if (success[frame].numUnpackStreams == 0)
      continue;
    zfree = 0;
    if (y == kSize) {
      for (handle = 1; handle < success[frame].numUnpackStreams; handle++) {
        if (parse_7zip_uint64(uid, notification) < 0)
          return (-1);
        zfree += *notification++;
      }
    }
    *notification++ = folder_uncompressed_size(&success[frame]) - zfree;
  }
  if (y == kSize) {
    if ((b = header_bytes(uid, 1)) == NULL)
      return (-1);
    y = *b;
  }
  for (frame = 0; frame < pixel_value; frame++) {
    nb_sections->digestsDefined[frame] = 0;
    nb_sections->buffer[frame] = 0;
  }
  numDigests = 0;
  for (frame = 0; frame < numFolders; frame++) {
    if (success[frame].numUnpackStreams != 1 || !success[frame].op)
      numDigests += (uint32_t)success[frame].numUnpackStreams;
  }
  if (y == kCRC) {
    struct _7z_digests tmpDigests;
    unsigned char *digestsDefined = nb_sections->digestsDefined;
    uint32_t *buffer = nb_sections->buffer;
    int tv_sec = 0;
    memset(&tmpDigests, 0, sizeof(tmpDigests));
    if (read_Digests(uid, &(tmpDigests), numDigests) < 0) {
      free_Digest(&tmpDigests);
      return (-1);
    }
    for (frame = 0; frame < numFolders; frame++) {
      if (success[frame].numUnpackStreams == 1 && success[frame].op) {
        *digestsDefined++ = 1;
        *buffer++ = success[frame].s_addr;
      } else {
        unsigned images;
        for (images = 0; images < success[frame].numUnpackStreams;
             images++, tv_sec++) {
          *digestsDefined++ = tmpDigests.sym[tv_sec];
          *buffer++ = tmpDigests.buffer[tv_sec];
        }
      }
    }
    free_Digest(&tmpDigests);
    if ((b = header_bytes(uid, 1)) == NULL)
      return (-1);
    y = *b;
  } /*
     *  Must be kEnd.
     */
  if (y != kEnd)
    return (-1);
  return (0);
}