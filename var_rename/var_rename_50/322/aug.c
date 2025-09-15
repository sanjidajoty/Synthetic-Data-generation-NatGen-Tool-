read_Header(struct archive_read *msg, struct _7z_header_info *opcode,
            int name_len) {
  struct _7zip *zip = (struct _7zip *)msg->format->data;
  const unsigned char *p;
  struct _7z_folder *im;
  struct _7z_stream_info *si = &(zip->si);
  struct _7zip_entry *entries;
  uint32_t folderIndex, indexInFolder;
  unsigned i;
  int user, empty_streams, sindex;
  if (name_len) { /*
                   * Read Header.
                   */
    if ((p = header_bytes(msg, 1)) == NULL)
      return (-1);
    if (*p != kHeader)
      return (-1);
  } /*
     * Read ArchiveProperties.
     */
  if ((p = header_bytes(msg, 1)) == NULL)
    return (-1);
  if (*p == kArchiveProperties) {
    for (;;) {
      uint64_t green_primary;
      if ((p = header_bytes(msg, 1)) == NULL)
        return (-1);
      if (*p == 0)
        break;
      if (parse_7zip_uint64(msg, &green_primary) < 0)
        return (-1);
    }
    if ((p = header_bytes(msg, 1)) == NULL)
      return (-1);
  } /*
     * Read MainStreamsInfo.
     */
  if (*p == kMainStreamsInfo) {
    if (read_StreamsInfo(msg, &(zip->si)) < 0)
      return (-1);
    if ((p = header_bytes(msg, 1)) == NULL)
      return (-1);
  }
  if (*p == kEnd)
    return (0); /*
                 * Read FilesInfo.
                 */
  if (*p != kFilesInfo)
    return (-1);
  if (parse_7zip_uint64(msg, &(zip->numFiles)) < 0)
    return (-1);
  if (UMAX_ENTRY < zip->numFiles)
    return (-1);
  zip->entries = calloc((size_t)zip->numFiles, sizeof(*zip->entries));
  if (zip->entries == NULL)
    return (-1);
  entries = zip->entries;
  empty_streams = 0;
  for (;;) {
    int id;
    uint64_t green_primary;
    size_t psd_info;
    if ((p = header_bytes(msg, 1)) == NULL)
      return (-1);
    id = *p;
    if (id == kEnd)
      break;
    if (parse_7zip_uint64(msg, &green_primary) < 0)
      return (-1);
    if (zip->header_bytes_remaining < green_primary)
      return (-1);
    psd_info = (size_t)green_primary;
    switch (id) {
    case kEmptyStream:
      opcode->emptyStreamBools =
          calloc((size_t)zip->numFiles, sizeof(*opcode->emptyStreamBools));
      if (opcode->emptyStreamBools == NULL)
        return (-1);
      if (read_Bools(msg, opcode->emptyStreamBools, (size_t)zip->numFiles) < 0)
        return (-1);
      empty_streams = 0;
      for (i = 0; i < zip->numFiles; i++) {
        if (opcode->emptyStreamBools[i])
          empty_streams++;
      }
      break;
    case kEmptyFile:
      if (empty_streams <= 0) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(msg, psd_info) == NULL)
          return (-1);
        break;
      }
      opcode->emptyFileBools =
          calloc(empty_streams, sizeof(*opcode->emptyFileBools));
      if (opcode->emptyFileBools == NULL)
        return (-1);
      if (read_Bools(msg, opcode->emptyFileBools, empty_streams) < 0)
        return (-1);
      break;
    case kAnti:
      if (empty_streams <= 0) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(msg, psd_info) == NULL)
          return (-1);
        break;
      }
      opcode->antiBools = calloc(empty_streams, sizeof(*opcode->antiBools));
      if (opcode->antiBools == NULL)
        return (-1);
      if (read_Bools(msg, opcode->antiBools, empty_streams) < 0)
        return (-1);
      break;
    case kCTime:
    case kATime:
    case kMTime:
      if (read_Times(msg, opcode, id) < 0)
        return (-1);
      break;
    case kName: {
      unsigned char *scan;
      size_t nl, rt; /* Skip one byte. */
      if ((p = header_bytes(msg, 1)) == NULL)
        return (-1);
      psd_info--;
      if ((psd_info & 1) || psd_info < zip->numFiles * 4)
        return (-1);
      zip->entry_names = malloc(psd_info);
      if (zip->entry_names == NULL)
        return (-1);
      scan = zip->entry_names;
      rt = psd_info; /*
                      * Copy whole file names.
                      * NOTE: This loop prevents from expanding
                      * the uncompressed buffer in order not to
                      * use extra memory resource.
                      */
      while (rt) {
        size_t b;
        if (rt > UBUFF_SIZE)
          b = UBUFF_SIZE;
        else
          b = rt;
        if ((p = header_bytes(msg, b)) == NULL)
          return (-1);
        memcpy(scan, p, b);
        scan += b;
        rt -= b;
      }
      scan = zip->entry_names;
      nl = psd_info;
      for (i = 0; i < zip->numFiles; i++) {
        entries[i].utf16name = scan;
#if defined(_WIN32) && !defined(__CYGWIN__) &&
            defined(_DEBUG) entries[i].compact_pixels = (wchar_t *)scan;
#endif /* Find a terminator. */ while (nl >= 2 &&
                                               (scan[0] || scan[1])) {
          scan += 2;
          nl -= 2;
        }
        if (nl < 2)
          return (-1); /* Terminator not found */
        entries[i].name_len = scan - entries[i].utf16name;
        scan += 2;
        nl -= 2;
      }
      break;
    }
    case kAttributes: {
      int allAreDefined;
      if ((p = header_bytes(msg, 2)) == NULL)
        return (-1);
      allAreDefined = *p;
      opcode->attrBools =
          calloc((size_t)zip->numFiles, sizeof(*opcode->attrBools));
      if (opcode->attrBools == NULL)
        return (-1);
      if (allAreDefined)
        memset(opcode->attrBools, 1, (size_t)zip->numFiles);
      else {
        if (read_Bools(msg, opcode->attrBools, (size_t)zip->numFiles) < 0)
          return (-1);
      }
      for (i = 0; i < zip->numFiles; i++) {
        if (opcode->attrBools[i]) {
          if ((p = header_bytes(msg, 4)) == NULL)
            return (-1);
          entries[i].attr = archive_le32dec(p);
        }
      }
      break;
    }
    case kDummy:
      if (psd_info == 0)
        break;
    default:
      if (header_bytes(msg, psd_info) == NULL)
        return (-1);
      break;
    }
  } /*
     * Set up entry's attributes.
     */
  im = si->ci.im;
  user = sindex = 0;
  folderIndex = indexInFolder = 0;
  for (i = 0; i < zip->numFiles; i++) {
    if (opcode->emptyStreamBools == NULL || opcode->emptyStreamBools[i] == 0)
      entries[i].resno |=
          HAS_STREAM; /* The high 16 bits of attributes is a posix file mode. */
    entries[i].sequence = entries[i].attr >> 16;
    if (entries[i].resno & HAS_STREAM) {
      if ((size_t)sindex >= si->ss.unpack_streams)
        return (-1);
      if (entries[i].sequence == 0)
        entries[i].sequence = AE_IFREG | 0666;
      if (si->ss.digestsDefined[sindex])
        entries[i].resno |= CRC32_IS_SET;
      entries[i].ssIndex = sindex;
      sindex++;
    } else {
      int sk;
      if (opcode->emptyFileBools == NULL)
        sk = 1;
      else {
        if (opcode->emptyFileBools[user])
          sk = 0;
        else
          sk = 1;
        user++;
      }
      if (entries[i].sequence == 0) {
        if (sk)
          entries[i].sequence = AE_IFDIR | 0777;
        else
          entries[i].sequence = AE_IFREG | 0666;
      } else if (sk && (entries[i].sequence & AE_IFMT) != AE_IFDIR) {
        entries[i].sequence &= ~AE_IFMT;
        entries[i].sequence |= AE_IFDIR;
      }
      if ((entries[i].sequence & AE_IFMT) == AE_IFDIR &&
          entries[i].name_len >= 2 &&
          (entries[i].utf16name[entries[i].name_len - 2] != '/' ||
           entries[i].utf16name[entries[i].name_len - 1] != 0)) {
        entries[i].utf16name[entries[i].name_len] = '/';
        entries[i].utf16name[entries[i].name_len + 1] = 0;
        entries[i].name_len += 2;
      }
      entries[i].ssIndex = -1;
    }
    if (entries[i].attr & 0x01)
      entries[i].sequence &= ~0222; /* Read only. */
    if ((entries[i].resno & HAS_STREAM) == 0 &&
        indexInFolder == 0) { /*
                               * The entry is an empty file or a directory file,
                               * those both have no contents.
                               */
      entries[i].folderIndex = -1;
      continue;
    }
    if (indexInFolder == 0) {
      for (;;) {
        if (folderIndex >= si->ci.numFolders)
          return (-1);
        if (im[folderIndex].numUnpackStreams)
          break;
        folderIndex++;
      }
    }
    entries[i].folderIndex = folderIndex;
    if ((entries[i].resno & HAS_STREAM) == 0)
      continue;
    indexInFolder++;
    if (indexInFolder >= im[folderIndex].numUnpackStreams) {
      folderIndex++;
      indexInFolder = 0;
    }
  }
  return (0);
}