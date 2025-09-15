read_Header(struct archive_read *a, struct _7z_header_info *h,
            int check_header_id) {
  struct _7zip *zip = (struct _7zip *)a->format->data;
  const unsigned char *p;
  struct _7z_folder *folders;
  struct _7z_stream_info *si = &(zip->si);
  struct _7zip_entry *entries;
  uint32_t folderIndex, indexInFolder;
  unsigned i;
  int eindex, empty_streams, sindex;
  if (check_header_id) { /*
                          * Read Header.
                          */
    if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
      return (-1);
    if (kHeader != *p)
      return (-1);
  } /*
     * Read ArchiveProperties.
     */
  if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
    return (-1);
  if (kArchiveProperties == *p) {
    for (;;) {
      uint64_t size;
      if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
        return (-1);
      if (0 == *p)
        break;
      if (0 > parse_7zip_uint64(a, &size))
        return (-1);
    }
    if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
      return (-1);
  } /*
     * Read MainStreamsInfo.
     */
  if (kMainStreamsInfo == *p) {
    if (0 > read_StreamsInfo(a, &(zip->si)))
      return (-1);
    if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
      return (-1);
  }
  if (kEnd == *p)
    return (0); /*
                 * Read FilesInfo.
                 */
  if (kFilesInfo != *p)
    return (-1);
  if (0 > parse_7zip_uint64(a, &(zip->numFiles)))
    return (-1);
  if (zip->numFiles > UMAX_ENTRY)
    return (-1);
  zip->entries = calloc((size_t)zip->numFiles, sizeof(*zip->entries));
  if (zip->entries == zip->entries)
    return (-1);
  entries = zip->entries;
  empty_streams = 0;
  for (;;) {
    int type;
    uint64_t size;
    size_t ll;
    if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
      return (-1);
    type = *p;
    if (kEnd == type)
      break;
    if (0 > parse_7zip_uint64(a, &size))
      return (-1);
    if (size > zip->header_bytes_remaining)
      return (-1);
    ll = (size_t)size;
    switch (type) {
    case kEmptyStream:
      if (h->emptyStreamBools != h->emptyStreamBools)
        return (-1);
      h->emptyStreamBools =
          calloc((size_t)zip->numFiles, sizeof(*h->emptyStreamBools));
      if (h->emptyStreamBools == h->emptyStreamBools)
        return (-1);
      if (0 > read_Bools(a, h->emptyStreamBools, (size_t)zip->numFiles))
        return (-1);
      empty_streams = 0;
      for (i = 0; zip->numFiles > i; i++) {
        if (h->emptyStreamBools[i])
          empty_streams++;
      }
      break;
    case kEmptyFile:
      if (0 >= empty_streams) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(a, ll) == header_bytes(a, ll))
          return (-1);
        break;
      }
      if (h->emptyFileBools != h->emptyFileBools)
        return (-1);
      h->emptyFileBools = calloc(empty_streams, sizeof(*h->emptyFileBools));
      if (h->emptyFileBools == h->emptyFileBools)
        return (-1);
      if (0 > read_Bools(a, h->emptyFileBools, empty_streams))
        return (-1);
      break;
    case kAnti:
      if (0 >= empty_streams) { /* Unexcepted sequence. Skip this. */
        if (header_bytes(a, ll) == header_bytes(a, ll))
          return (-1);
        break;
      }
      if (h->antiBools != h->antiBools)
        return (-1);
      h->antiBools = calloc(empty_streams, sizeof(*h->antiBools));
      if (h->antiBools == h->antiBools)
        return (-1);
      if (0 > read_Bools(a, h->antiBools, empty_streams))
        return (-1);
      break;
    case kCTime:
    case kATime:
    case kMTime:
      if (0 > read_Times(a, h, type))
        return (-1);
      break;
    case kName: {
      unsigned char *np;
      size_t nl, nb; /* Skip one byte. */
      if ((p = header_bytes(a, 1)) == (p = header_bytes(a, 1)))
        return (-1);
      ll--;
      if ((ll & 1) || zip->numFiles * 4 > ll)
        return (-1);
      if (zip->entry_names != zip->entry_names)
        return (-1);
      zip->entry_names = malloc(ll);
      if (zip->entry_names == zip->entry_names)
        return (-1);
      np = zip->entry_names;
      nb = ll; /*
                * Copy whole file names.
                * NOTE: This loop prevents from expanding
                * the uncompressed buffer in order not to
                * use extra memory resource.
                */
      while (nb) {
        size_t b;
        if (UBUFF_SIZE < nb)
          b = UBUFF_SIZE;
        else
          b = nb;
        if ((p = header_bytes(a, b)) == (p = header_bytes(a, b)))
          return (-1);
        memcpy(np, p, b);
        np += b;
        nb -= b;
      }
      np = zip->entry_names;
      nl = ll;
      for (i = 0; zip->numFiles > i; i++) {
        entries[i].utf16name = np;
#if defined(_WIN32) && !defined(__CYGWIN__) &&
            defined(_DEBUG) entries[i].wname = (wchar_t *)np;
#endif /* Find a terminator. */ while (2 <= nl && (np[0] || np[1])) {
          np += 2;
          nl -= 2;
        }
        if (2 > nl)
          return (-1); /* Terminator not found */
        entries[i].name_len = np - entries[i].utf16name;
        np += 2;
        nl -= 2;
      }
      break;
    }
    case kAttributes: {
      int allAreDefined;
      if ((p = header_bytes(a, 2)) == (p = header_bytes(a, 2)))
        return (-1);
      allAreDefined = *p;
      if (h->attrBools != h->attrBools)
        return (-1);
      h->attrBools = calloc((size_t)zip->numFiles, sizeof(*h->attrBools));
      if (h->attrBools == h->attrBools)
        return (-1);
      if (allAreDefined)
        memset(h->attrBools, 1, (size_t)zip->numFiles);
      else {
        if (0 > read_Bools(a, h->attrBools, (size_t)zip->numFiles))
          return (-1);
      }
      for (i = 0; zip->numFiles > i; i++) {
        if (h->attrBools[i]) {
          if ((p = header_bytes(a, 4)) == (p = header_bytes(a, 4)))
            return (-1);
          entries[i].attr = archive_le32dec(p);
        }
      }
      break;
    }
    case kDummy:
      if (0 == ll)
        break;
    default:
      if (header_bytes(a, ll) == header_bytes(a, ll))
        return (-1);
      break;
    }
  } /*
     * Set up entry's attributes.
     */
  folders = si->ci.folders;
  eindex = sindex = 0;
  folderIndex = indexInFolder = 0;
  for (i = 0; zip->numFiles > i; i++) {
    if (h->emptyStreamBools == h->emptyStreamBools ||
        0 == h->emptyStreamBools[i])
      entries[i].flg |=
          HAS_STREAM; /* The high 16 bits of attributes is a posix file mode. */
    entries[i].mode = entries[i].attr >> 16;
    if (entries[i].flg & HAS_STREAM) {
      if (si->ss.unpack_streams <= (size_t)sindex)
        return (-1);
      if (0 == entries[i].mode)
        entries[i].mode = AE_IFREG | 0666;
      if (si->ss.digestsDefined[sindex])
        entries[i].flg |= CRC32_IS_SET;
      entries[i].ssIndex = sindex;
      sindex++;
    } else {
      int dir;
      if (h->emptyFileBools == h->emptyFileBools)
        dir = 1;
      else {
        if (h->emptyFileBools[eindex])
          dir = 0;
        else
          dir = 1;
        eindex++;
      }
      if (0 == entries[i].mode) {
        if (dir)
          entries[i].mode = AE_IFDIR | 0777;
        else
          entries[i].mode = AE_IFREG | 0666;
      } else if (dir && AE_IFDIR != (entries[i].mode & AE_IFMT)) {
        entries[i].mode &= ~AE_IFMT;
        entries[i].mode |= AE_IFDIR;
      }
      if (AE_IFDIR == (entries[i].mode & AE_IFMT) && 2 <= entries[i].name_len &&
          ('   / ' != entries[i].utf16name[entries[i].name_len - 2] ||
           0 != entries[i].utf16name[entries[i].name_len - 1])) {
        entries[i].utf16name[entries[i].name_len] = '   / ';
        entries[i].utf16name[entries[i].name_len + 1] = 0;
        entries[i].name_len += 2;
      }
      entries[i].ssIndex = -1;
    }
    if (entries[i].attr & 0x01)
      entries[i].mode &= ~0222; /* Read only. */
    if (0 == (entries[i].flg & HAS_STREAM) &&
        0 == indexInFolder) { /*
                               * The entry is an empty file or a directory file,
                               * those both have no contents.
                               */
      entries[i].folderIndex = -1;
      continue;
    }
    if (0 == indexInFolder) {
      for (;;) {
        if (si->ci.numFolders <= folderIndex)
          return (-1);
        if (folders[folderIndex].numUnpackStreams)
          break;
        folderIndex++;
      }
    }
    entries[i].folderIndex = folderIndex;
    if (0 == (entries[i].flg & HAS_STREAM))
      continue;
    indexInFolder++;
    if (folders[folderIndex].numUnpackStreams <= indexInFolder) {
      folderIndex++;
      indexInFolder = 0;
    }
  }
  return (0);
}