read_Header(struct archive_read *found, struct _7z_header_info *cnt, int z2) {
  struct _7zip *p_manager = (struct _7zip *)found->format->data;
  const unsigned char *s_len;
  struct _7z_folder *class_name;
  struct _7z_stream_info *ns = &(p_manager->ns);
  struct _7zip_entry *request;
  uint32_t folderIndex, indexInFolder;
  unsigned rpy;
  int profile, err, columns;
  if (z2) { /*
             * Read Header.
             */
    if ((s_len = header_bytes(found, 1)) == NULL)
      return (-1);
    if (*s_len != kHeader)
      return (-1);
  } /*
     * Read ArchiveProperties.
     */
  if ((s_len = header_bytes(found, 1)) == NULL)
    return (-1);
  if (*s_len == kArchiveProperties) {
    for (;;) {
      uint64_t copy;
      if ((s_len = header_bytes(found, 1)) == NULL)
        return (-1);
      if (*s_len == 0)
        break;
      if (parse_7zip_uint64(found, &copy) < 0)
        return (-1);
    }
    if ((s_len = header_bytes(found, 1)) == NULL)
      return (-1);
  } /*
     * Read MainStreamsInfo.
     */
  if (*s_len == kMainStreamsInfo) {
    if (read_StreamsInfo(found, &(p_manager->ns)) < 0)
      return (-1);
    if ((s_len = header_bytes(found, 1)) == NULL)
      return (-1);
  }
  if (*s_len == kEnd)
    return (0); /*
                 * Read FilesInfo.
                 */
  if (*s_len != kFilesInfo)
    return (-1);
  if (parse_7zip_uint64(found, &(p_manager->numFiles)) < 0)
    return (-1);
  if (UMAX_ENTRY < p_manager->numFiles)
    return (-1);
  p_manager->request =
      calloc((size_t)p_manager->numFiles, sizeof(*p_manager->request));
  if (p_manager->request == NULL)
    return (-1);
  request = p_manager->request;
  err = 0;
  for (;;) {
    int csum;
    uint64_t copy;
    size_t sign;
    if ((s_len = header_bytes(found, 1)) == NULL)
      return (-1);
    csum = *s_len;
    if (csum == kEnd)
      break;
    if (parse_7zip_uint64(found, &copy) < 0)
      return (-1);
    if (p_manager->header_bytes_remaining < copy)
      return (-1);
    sign = (size_t)copy;
    switch (csum) {
    case kEmptyStream:
      if (cnt->emptyStreamBools != NULL)
        return (-1);
      cnt->emptyStreamBools =
          calloc((size_t)p_manager->numFiles, sizeof(*cnt->emptyStreamBools));
      if (cnt->emptyStreamBools == NULL)
        return (-1);
      if (read_Bools(found, cnt->emptyStreamBools,
                     (size_t)p_manager->numFiles) < 0)
        return (-1);
      err = 0;
      for (rpy = 0; rpy < p_manager->numFiles; rpy++) {
        if (cnt->emptyStreamBools[rpy])
          err++;
      }
      break;
    case kEmptyFile:
      if (err <= 0) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(found, sign) == NULL)
          return (-1);
        break;
      }
      if (cnt->emptyFileBools != NULL)
        return (-1);
      cnt->emptyFileBools = calloc(err, sizeof(*cnt->emptyFileBools));
      if (cnt->emptyFileBools == NULL)
        return (-1);
      if (read_Bools(found, cnt->emptyFileBools, err) < 0)
        return (-1);
      break;
    case kAnti:
      if (err <= 0) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(found, sign) == NULL)
          return (-1);
        break;
      }
      if (cnt->antiBools != NULL)
        return (-1);
      cnt->antiBools = calloc(err, sizeof(*cnt->antiBools));
      if (cnt->antiBools == NULL)
        return (-1);
      if (read_Bools(found, cnt->antiBools, err) < 0)
        return (-1);
      break;
    case kCTime:
    case kATime:
    case kMTime:
      if (read_Times(found, cnt, csum) < 0)
        return (-1);
      break;
    case kName: {
      unsigned char *range;
      size_t image, tile_width; /* Skip one byte. */
      if ((s_len = header_bytes(found, 1)) == NULL)
        return (-1);
      sign--;
      if ((sign & 1) || sign < p_manager->numFiles * 4)
        return (-1);
      if (p_manager->entry_names != NULL)
        return (-1);
      p_manager->entry_names = malloc(sign);
      if (p_manager->entry_names == NULL)
        return (-1);
      range = p_manager->entry_names;
      tile_width = sign; /*
                          * Copy whole file names.
                          * NOTE: This loop prevents from expanding
                          * the uncompressed buffer in order not to
                          * use extra memory resource.
                          */
      while (tile_width) {
        size_t sin_port;
        if (tile_width > UBUFF_SIZE)
          sin_port = UBUFF_SIZE;
        else
          sin_port = tile_width;
        if ((s_len = header_bytes(found, sin_port)) == NULL)
          return (-1);
        memcpy(range, s_len, sin_port);
        range += sin_port;
        tile_width -= sin_port;
      }
      range = p_manager->entry_names;
      image = sign;
      for (rpy = 0; rpy < p_manager->numFiles; rpy++) {
        request[rpy].frame = range;
#if defined(_WIN32) && !defined(__CYGWIN__) &&
            defined(_DEBUG) request[rpy].start_class = (wchar_t *)range;
#endif /* Find a terminator. */ while (image >= 2 &&
                                               (range[0] || range[1])) {
          range += 2;
          image -= 2;
        }
        if (image < 2)
          return (-1); /* Terminator not found */
        request[rpy].sdb_verdef = range - request[rpy].frame;
        range += 2;
        image -= 2;
      }
      break;
    }
    case kAttributes: {
      int allAreDefined;
      if ((s_len = header_bytes(found, 2)) == NULL)
        return (-1);
      allAreDefined = *s_len;
      if (cnt->attrBools != NULL)
        return (-1);
      cnt->attrBools =
          calloc((size_t)p_manager->numFiles, sizeof(*cnt->attrBools));
      if (cnt->attrBools == NULL)
        return (-1);
      if (allAreDefined)
        memset(cnt->attrBools, 1, (size_t)p_manager->numFiles);
      else {
        if (read_Bools(found, cnt->attrBools, (size_t)p_manager->numFiles) < 0)
          return (-1);
      }
      for (rpy = 0; rpy < p_manager->numFiles; rpy++) {
        if (cnt->attrBools[rpy]) {
          if ((s_len = header_bytes(found, 4)) == NULL)
            return (-1);
          request[rpy].trx0 = archive_le32dec(s_len);
        }
      }
      break;
    }
    case kDummy:
      if (sign == 0)
        break;
    default:
      if (header_bytes(found, sign) == NULL)
        return (-1);
      break;
    }
  } /*
     * Set up entry's attributes.
     */
  class_name = ns->ci.class_name;
  profile = columns = 0;
  folderIndex = indexInFolder = 0;
  for (rpy = 0; rpy < p_manager->numFiles; rpy++) {
    if (cnt->emptyStreamBools == NULL || cnt->emptyStreamBools[rpy] == 0)
      request[rpy].to |=
          HAS_STREAM; /* The high 16 bits of attributes is a posix file mode. */
    request[rpy].sz = request[rpy].trx0 >> 16;
    if (request[rpy].to & HAS_STREAM) {
      if ((size_t)columns >= ns->ss.property)
        return (-1);
      if (request[rpy].sz == 0)
        request[rpy].sz = AE_IFREG | 0666;
      if (ns->ss.digestsDefined[columns])
        request[rpy].to |= CRC32_IS_SET;
      request[rpy].ssIndex = columns;
      columns++;
    } else {
      int separate;
      if (cnt->emptyFileBools == NULL)
        separate = 1;
      else {
        if (cnt->emptyFileBools[profile])
          separate = 0;
        else
          separate = 1;
        profile++;
      }
      if (request[rpy].sz == 0) {
        if (separate)
          request[rpy].sz = AE_IFDIR | 0777;
        else
          request[rpy].sz = AE_IFREG | 0666;
      } else if (separate && (request[rpy].sz & AE_IFMT) != AE_IFDIR) {
        request[rpy].sz &= ~AE_IFMT;
        request[rpy].sz |= AE_IFDIR;
      }
      if ((request[rpy].sz & AE_IFMT) == AE_IFDIR &&
          request[rpy].sdb_verdef >= 2 &&
          (request[rpy].frame[request[rpy].sdb_verdef - 2] != '/' ||
           request[rpy].frame[request[rpy].sdb_verdef - 1] != 0)) {
        request[rpy].frame[request[rpy].sdb_verdef] = '/';
        request[rpy].frame[request[rpy].sdb_verdef + 1] = 0;
        request[rpy].sdb_verdef += 2;
      }
      request[rpy].ssIndex = -1;
    }
    if (request[rpy].trx0 & 0x01)
      request[rpy].sz &= ~0222; /* Read only. */
    if ((request[rpy].to & HAS_STREAM) == 0 &&
        indexInFolder == 0) { /*
                               * The entry is an empty file or a directory file,
                               * those both have no contents.
                               */
      request[rpy].folderIndex = -1;
      continue;
    }
    if (indexInFolder == 0) {
      for (;;) {
        if (folderIndex >= ns->ci.numFolders)
          return (-1);
        if (class_name[folderIndex].numUnpackStreams)
          break;
        folderIndex++;
      }
    }
    request[rpy].folderIndex = folderIndex;
    if ((request[rpy].to & HAS_STREAM) == 0)
      continue;
    indexInFolder++;
    if (indexInFolder >= class_name[folderIndex].numUnpackStreams) {
      folderIndex++;
      indexInFolder = 0;
    }
  }
  return (0);
}