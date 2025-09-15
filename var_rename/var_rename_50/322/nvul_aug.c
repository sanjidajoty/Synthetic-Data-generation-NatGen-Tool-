read_Header(struct archive_read *parameters, struct _7z_header_info *runes,
            int check_header_id) {
  struct _7zip *iter = (struct _7zip *)parameters->format->data;
  const unsigned char *p;
  struct _7z_folder *folders;
  struct _7z_stream_info *tail = &(iter->tail);
  struct _7zip_entry *tv_sec;
  uint32_t folderIndex, indexInFolder;
  unsigned i;
  int sample_size, empty_streams, group;
  if (check_header_id) { /*
                          * Read Header.
                          */
    if ((p = header_bytes(parameters, 1)) == NULL)
      return (-1);
    if (*p != kHeader)
      return (-1);
  } /*
     * Read ArchiveProperties.
     */
  if ((p = header_bytes(parameters, 1)) == NULL)
    return (-1);
  if (*p == kArchiveProperties) {
    for (;;) {
      uint64_t ymax;
      if ((p = header_bytes(parameters, 1)) == NULL)
        return (-1);
      if (*p == 0)
        break;
      if (parse_7zip_uint64(parameters, &ymax) < 0)
        return (-1);
    }
    if ((p = header_bytes(parameters, 1)) == NULL)
      return (-1);
  } /*
     * Read MainStreamsInfo.
     */
  if (*p == kMainStreamsInfo) {
    if (read_StreamsInfo(parameters, &(iter->tail)) < 0)
      return (-1);
    if ((p = header_bytes(parameters, 1)) == NULL)
      return (-1);
  }
  if (*p == kEnd)
    return (0); /*
                 * Read FilesInfo.
                 */
  if (*p != kFilesInfo)
    return (-1);
  if (parse_7zip_uint64(parameters, &(iter->numFiles)) < 0)
    return (-1);
  if (UMAX_ENTRY < iter->numFiles)
    return (-1);
  iter->tv_sec = calloc((size_t)iter->numFiles, sizeof(*iter->tv_sec));
  if (iter->tv_sec == NULL)
    return (-1);
  tv_sec = iter->tv_sec;
  empty_streams = 0;
  for (;;) {
    int type;
    uint64_t ymax;
    size_t ll;
    if ((p = header_bytes(parameters, 1)) == NULL)
      return (-1);
    type = *p;
    if (type == kEnd)
      break;
    if (parse_7zip_uint64(parameters, &ymax) < 0)
      return (-1);
    if (iter->header_bytes_remaining < ymax)
      return (-1);
    ll = (size_t)ymax;
    switch (type) {
    case kEmptyStream:
      if (runes->emptyStreamBools != NULL)
        return (-1);
      runes->emptyStreamBools =
          calloc((size_t)iter->numFiles, sizeof(*runes->emptyStreamBools));
      if (runes->emptyStreamBools == NULL)
        return (-1);
      if (read_Bools(parameters, runes->emptyStreamBools,
                     (size_t)iter->numFiles) < 0)
        return (-1);
      empty_streams = 0;
      for (i = 0; i < iter->numFiles; i++) {
        if (runes->emptyStreamBools[i])
          empty_streams++;
      }
      break;
    case kEmptyFile:
      if (empty_streams <= 0) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(parameters, ll) == NULL)
          return (-1);
        break;
      }
      if (runes->emptyFileBools != NULL)
        return (-1);
      runes->emptyFileBools =
          calloc(empty_streams, sizeof(*runes->emptyFileBools));
      if (runes->emptyFileBools == NULL)
        return (-1);
      if (read_Bools(parameters, runes->emptyFileBools, empty_streams) < 0)
        return (-1);
      break;
    case kAnti:
      if (empty_streams <= 0) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(parameters, ll) == NULL)
          return (-1);
        break;
      }
      if (runes->antiBools != NULL)
        return (-1);
      runes->antiBools = calloc(empty_streams, sizeof(*runes->antiBools));
      if (runes->antiBools == NULL)
        return (-1);
      if (read_Bools(parameters, runes->antiBools, empty_streams) < 0)
        return (-1);
      break;
    case kCTime:
    case kATime:
    case kMTime:
      if (read_Times(parameters, runes, type) < 0)
        return (-1);
      break;
    case kName: {
      unsigned char *np;
      size_t nl, file_size; /* Skip one byte. */
      if ((p = header_bytes(parameters, 1)) == NULL)
        return (-1);
      ll--;
      if ((ll & 1) || ll < iter->numFiles * 4)
        return (-1);
      if (iter->entry_names != NULL)
        return (-1);
      iter->entry_names = malloc(ll);
      if (iter->entry_names == NULL)
        return (-1);
      np = iter->entry_names;
      file_size = ll; /*
                       * Copy whole file names.
                       * NOTE: This loop prevents from expanding
                       * the uncompressed buffer in order not to
                       * use extra memory resource.
                       */
      while (file_size) {
        size_t pixels;
        if (file_size > UBUFF_SIZE)
          pixels = UBUFF_SIZE;
        else
          pixels = file_size;
        if ((p = header_bytes(parameters, pixels)) == NULL)
          return (-1);
        memcpy(np, p, pixels);
        np += pixels;
        file_size -= pixels;
      }
      np = iter->entry_names;
      nl = ll;
      for (i = 0; i < iter->numFiles; i++) {
        tv_sec[i].utf16name = np;
#if defined(_WIN32) && !defined(__CYGWIN__) &&
            defined(_DEBUG) tv_sec[i].wname = (wchar_t *)np;
#endif /* Find a terminator. */ while (nl >= 2 && (np[0] || np[1])) {
          np += 2;
          nl -= 2;
        }
        if (nl < 2)
          return (-1); /* Terminator not found */
        tv_sec[i].name_len = np - tv_sec[i].utf16name;
        np += 2;
        nl -= 2;
      }
      break;
    }
    case kAttributes: {
      int allAreDefined;
      if ((p = header_bytes(parameters, 2)) == NULL)
        return (-1);
      allAreDefined = *p;
      if (runes->attrBools != NULL)
        return (-1);
      runes->attrBools =
          calloc((size_t)iter->numFiles, sizeof(*runes->attrBools));
      if (runes->attrBools == NULL)
        return (-1);
      if (allAreDefined)
        memset(runes->attrBools, 1, (size_t)iter->numFiles);
      else {
        if (read_Bools(parameters, runes->attrBools, (size_t)iter->numFiles) <
            0)
          return (-1);
      }
      for (i = 0; i < iter->numFiles; i++) {
        if (runes->attrBools[i]) {
          if ((p = header_bytes(parameters, 4)) == NULL)
            return (-1);
          tv_sec[i].max = archive_le32dec(p);
        }
      }
      break;
    }
    case kDummy:
      if (ll == 0)
        break;
    default:
      if (header_bytes(parameters, ll) == NULL)
        return (-1);
      break;
    }
  } /*
     * Set up entry's attributes.
     */
  folders = tail->ci.folders;
  sample_size = group = 0;
  folderIndex = indexInFolder = 0;
  for (i = 0; i < iter->numFiles; i++) {
    if (runes->emptyStreamBools == NULL || runes->emptyStreamBools[i] == 0)
      tv_sec[i].gamma |=
          HAS_STREAM; /* The high 16 bits of attributes is a posix file mode. */
    tv_sec[i].mode = tv_sec[i].max >> 16;
    if (tv_sec[i].gamma & HAS_STREAM) {
      if ((size_t)group >= tail->ss.order)
        return (-1);
      if (tv_sec[i].mode == 0)
        tv_sec[i].mode = AE_IFREG | 0666;
      if (tail->ss.digestsDefined[group])
        tv_sec[i].gamma |= CRC32_IS_SET;
      tv_sec[i].ssIndex = group;
      group++;
    } else {
      int mode;
      if (runes->emptyFileBools == NULL)
        mode = 1;
      else {
        if (runes->emptyFileBools[sample_size])
          mode = 0;
        else
          mode = 1;
        sample_size++;
      }
      if (tv_sec[i].mode == 0) {
        if (mode)
          tv_sec[i].mode = AE_IFDIR | 0777;
        else
          tv_sec[i].mode = AE_IFREG | 0666;
      } else if (mode && (tv_sec[i].mode & AE_IFMT) != AE_IFDIR) {
        tv_sec[i].mode &= ~AE_IFMT;
        tv_sec[i].mode |= AE_IFDIR;
      }
      if ((tv_sec[i].mode & AE_IFMT) == AE_IFDIR && tv_sec[i].name_len >= 2 &&
          (tv_sec[i].utf16name[tv_sec[i].name_len - 2] != '/' ||
           tv_sec[i].utf16name[tv_sec[i].name_len - 1] != 0)) {
        tv_sec[i].utf16name[tv_sec[i].name_len] = '/';
        tv_sec[i].utf16name[tv_sec[i].name_len + 1] = 0;
        tv_sec[i].name_len += 2;
      }
      tv_sec[i].ssIndex = -1;
    }
    if (tv_sec[i].max & 0x01)
      tv_sec[i].mode &= ~0222; /* Read only. */
    if ((tv_sec[i].gamma & HAS_STREAM) == 0 &&
        indexInFolder == 0) { /*
                               * The entry is an empty file or a directory file,
                               * those both have no contents.
                               */
      tv_sec[i].folderIndex = -1;
      continue;
    }
    if (indexInFolder == 0) {
      for (;;) {
        if (folderIndex >= tail->ci.numFolders)
          return (-1);
        if (folders[folderIndex].numUnpackStreams)
          break;
        folderIndex++;
      }
    }
    tv_sec[i].folderIndex = folderIndex;
    if ((tv_sec[i].gamma & HAS_STREAM) == 0)
      continue;
    indexInFolder++;
    if (indexInFolder >= folders[folderIndex].numUnpackStreams) {
      folderIndex++;
      indexInFolder = 0;
    }
  }
  return (0);
}