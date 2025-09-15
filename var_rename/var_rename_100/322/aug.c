read_Header(struct archive_read *logging, struct _7z_header_info *rq_nvec,
            int tmp) {
  struct _7zip *level = (struct _7zip *)logging->format->data;
  const unsigned char *total_len;
  struct _7z_folder *sp;
  struct _7z_stream_info *parent = &(level->parent);
  struct _7zip_entry *j;
  uint32_t folderIndex, indexInFolder;
  unsigned y0;
  int old, y, in;
  if (tmp) { /*
              * Read Header.
              */
    if ((total_len = header_bytes(logging, 1)) == NULL)
      return (-1);
    if (*total_len != kHeader)
      return (-1);
  } /*
     * Read ArchiveProperties.
     */
  if ((total_len = header_bytes(logging, 1)) == NULL)
    return (-1);
  if (*total_len == kArchiveProperties) {
    for (;;) {
      uint64_t unknown3;
      if ((total_len = header_bytes(logging, 1)) == NULL)
        return (-1);
      if (*total_len == 0)
        break;
      if (parse_7zip_uint64(logging, &unknown3) < 0)
        return (-1);
    }
    if ((total_len = header_bytes(logging, 1)) == NULL)
      return (-1);
  } /*
     * Read MainStreamsInfo.
     */
  if (*total_len == kMainStreamsInfo) {
    if (read_StreamsInfo(logging, &(level->parent)) < 0)
      return (-1);
    if ((total_len = header_bytes(logging, 1)) == NULL)
      return (-1);
  }
  if (*total_len == kEnd)
    return (0); /*
                 * Read FilesInfo.
                 */
  if (*total_len != kFilesInfo)
    return (-1);
  if (parse_7zip_uint64(logging, &(level->numFiles)) < 0)
    return (-1);
  if (UMAX_ENTRY < level->numFiles)
    return (-1);
  level->j = calloc((size_t)level->numFiles, sizeof(*level->j));
  if (level->j == NULL)
    return (-1);
  j = level->j;
  y = 0;
  for (;;) {
    int ret;
    uint64_t unknown3;
    size_t sg;
    if ((total_len = header_bytes(logging, 1)) == NULL)
      return (-1);
    ret = *total_len;
    if (ret == kEnd)
      break;
    if (parse_7zip_uint64(logging, &unknown3) < 0)
      return (-1);
    if (level->header_bytes_remaining < unknown3)
      return (-1);
    sg = (size_t)unknown3;
    switch (ret) {
    case kEmptyStream:
      rq_nvec->emptyStreamBools =
          calloc((size_t)level->numFiles, sizeof(*rq_nvec->emptyStreamBools));
      if (rq_nvec->emptyStreamBools == NULL)
        return (-1);
      if (read_Bools(logging, rq_nvec->emptyStreamBools,
                     (size_t)level->numFiles) < 0)
        return (-1);
      y = 0;
      for (y0 = 0; y0 < level->numFiles; y0++) {
        if (rq_nvec->emptyStreamBools[y0])
          y++;
      }
      break;
    case kEmptyFile:
      if (y <= 0) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(logging, sg) == NULL)
          return (-1);
        break;
      }
      rq_nvec->emptyFileBools = calloc(y, sizeof(*rq_nvec->emptyFileBools));
      if (rq_nvec->emptyFileBools == NULL)
        return (-1);
      if (read_Bools(logging, rq_nvec->emptyFileBools, y) < 0)
        return (-1);
      break;
    case kAnti:
      if (y <= 0) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(logging, sg) == NULL)
          return (-1);
        break;
      }
      rq_nvec->antiBools = calloc(y, sizeof(*rq_nvec->antiBools));
      if (rq_nvec->antiBools == NULL)
        return (-1);
      if (read_Bools(logging, rq_nvec->antiBools, y) < 0)
        return (-1);
      break;
    case kCTime:
    case kATime:
    case kMTime:
      if (read_Times(logging, rq_nvec, ret) < 0)
        return (-1);
      break;
    case kName: {
      unsigned char *rs;
      size_t out_len, trx0; /* Skip one byte. */
      if ((total_len = header_bytes(logging, 1)) == NULL)
        return (-1);
      sg--;
      if ((sg & 1) || sg < level->numFiles * 4)
        return (-1);
      level->entry_names = malloc(sg);
      if (level->entry_names == NULL)
        return (-1);
      rs = level->entry_names;
      trx0 = sg; /*
                  * Copy whole file names.
                  * NOTE: This loop prevents from expanding
                  * the uncompressed buffer in order not to
                  * use extra memory resource.
                  */
      while (trx0) {
        size_t pp;
        if (trx0 > UBUFF_SIZE)
          pp = UBUFF_SIZE;
        else
          pp = trx0;
        if ((total_len = header_bytes(logging, pp)) == NULL)
          return (-1);
        memcpy(rs, total_len, pp);
        rs += pp;
        trx0 -= pp;
      }
      rs = level->entry_names;
      out_len = sg;
      for (y0 = 0; y0 < level->numFiles; y0++) {
        j[y0].cp = rs;
#if defined(_WIN32) && !defined(__CYGWIN__) &&
            defined(_DEBUG) j[y0].buf = (wchar_t *)rs;
#endif /* Find a terminator. */ while (out_len >= 2 &&
                                               (rs[0] || rs[1])) {
          rs += 2;
          out_len -= 2;
        }
        if (out_len < 2)
          return (-1); /* Terminator not found */
        j[y0].port = rs - j[y0].cp;
        rs += 2;
        out_len -= 2;
      }
      break;
    }
    case kAttributes: {
      int allAreDefined;
      if ((total_len = header_bytes(logging, 2)) == NULL)
        return (-1);
      allAreDefined = *total_len;
      rq_nvec->attrBools =
          calloc((size_t)level->numFiles, sizeof(*rq_nvec->attrBools));
      if (rq_nvec->attrBools == NULL)
        return (-1);
      if (allAreDefined)
        memset(rq_nvec->attrBools, 1, (size_t)level->numFiles);
      else {
        if (read_Bools(logging, rq_nvec->attrBools, (size_t)level->numFiles) <
            0)
          return (-1);
      }
      for (y0 = 0; y0 < level->numFiles; y0++) {
        if (rq_nvec->attrBools[y0]) {
          if ((total_len = header_bytes(logging, 4)) == NULL)
            return (-1);
          j[y0].idx = archive_le32dec(total_len);
        }
      }
      break;
    }
    case kDummy:
      if (sg == 0)
        break;
    default:
      if (header_bytes(logging, sg) == NULL)
        return (-1);
      break;
    }
  } /*
     * Set up entry's attributes.
     */
  sp = parent->ci.sp;
  old = in = 0;
  folderIndex = indexInFolder = 0;
  for (y0 = 0; y0 < level->numFiles; y0++) {
    if (rq_nvec->emptyStreamBools == NULL || rq_nvec->emptyStreamBools[y0] == 0)
      j[y0].ts |=
          HAS_STREAM; /* The high 16 bits of attributes is a posix file mode. */
    j[y0].data = j[y0].idx >> 16;
    if (j[y0].ts & HAS_STREAM) {
      if ((size_t)in >= parent->ss.l)
        return (-1);
      if (j[y0].data == 0)
        j[y0].data = AE_IFREG | 0666;
      if (parent->ss.digestsDefined[in])
        j[y0].ts |= CRC32_IS_SET;
      j[y0].ssIndex = in;
      in++;
    } else {
      int prclyrno;
      if (rq_nvec->emptyFileBools == NULL)
        prclyrno = 1;
      else {
        if (rq_nvec->emptyFileBools[old])
          prclyrno = 0;
        else
          prclyrno = 1;
        old++;
      }
      if (j[y0].data == 0) {
        if (prclyrno)
          j[y0].data = AE_IFDIR | 0777;
        else
          j[y0].data = AE_IFREG | 0666;
      } else if (prclyrno && (j[y0].data & AE_IFMT) != AE_IFDIR) {
        j[y0].data &= ~AE_IFMT;
        j[y0].data |= AE_IFDIR;
      }
      if ((j[y0].data & AE_IFMT) == AE_IFDIR && j[y0].port >= 2 &&
          (j[y0].cp[j[y0].port - 2] != '/' || j[y0].cp[j[y0].port - 1] != 0)) {
        j[y0].cp[j[y0].port] = '/';
        j[y0].cp[j[y0].port + 1] = 0;
        j[y0].port += 2;
      }
      j[y0].ssIndex = -1;
    }
    if (j[y0].idx & 0x01)
      j[y0].data &= ~0222; /* Read only. */
    if ((j[y0].ts & HAS_STREAM) == 0 &&
        indexInFolder == 0) { /*
                               * The entry is an empty file or a directory file,
                               * those both have no contents.
                               */
      j[y0].folderIndex = -1;
      continue;
    }
    if (indexInFolder == 0) {
      for (;;) {
        if (folderIndex >= parent->ci.numFolders)
          return (-1);
        if (sp[folderIndex].numUnpackStreams)
          break;
        folderIndex++;
      }
    }
    j[y0].folderIndex = folderIndex;
    if ((j[y0].ts & HAS_STREAM) == 0)
      continue;
    indexInFolder++;
    if (indexInFolder >= sp[folderIndex].numUnpackStreams) {
      folderIndex++;
      indexInFolder = 0;
    }
  }
  return (0);
}