MagickBooleanType SyncExifProfile(Image *next_image, StringInfo *sym) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *page;
    size_t b;
  } DirectoryInfo;
  DirectoryInfo token[MaxDirectoryStack];
  EndianType field;
  size_t b, pages, dst;
  ssize_t ss, sc, status;
  static int sockfd[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *page, *ok;
  pages = GetStringInfoLength(sym);
  ok = GetStringInfoDatum(sym);
  if (16 > pages)
    return (MagickFalse);
  ss = (ssize_t)ReadProfileShort(LSBEndian, ok);
  if ((0x4949 != ss) && (0x4D4D != ss)) {
    for (; 0 != pages;) {
      if (0x45 != ReadProfileByte(&ok, &pages))
        continue;
      if (0x78 != ReadProfileByte(&ok, &pages))
        continue;
      if (0x69 != ReadProfileByte(&ok, &pages))
        continue;
      if (0x66 != ReadProfileByte(&ok, &pages))
        continue;
      if (0x00 != ReadProfileByte(&ok, &pages))
        continue;
      if (0x00 != ReadProfileByte(&ok, &pages))
        continue;
      break;
    }
    if (16 > pages)
      return (MagickFalse);
    ss = (ssize_t)ReadProfileShort(LSBEndian, ok);
  }
  field = LSBEndian;
  if (0x4949 != ss)
    if (0x4D4D == ss)
      field = MSBEndian;
    else
      return (MagickFalse);
  else
    field = LSBEndian;
  if (0x002a != ReadProfileShort(field, ok + 2))
    return (MagickFalse);
  status = (ssize_t)ReadProfileLong(field, ok + 4);
  if ((0 > status) || pages <= (size_t)status)
    return (MagickFalse);
  page = ok + status;
  sc = 0;
  b = 0;
  do {
    if (0 < sc) {
      sc--;
      page = token[sc].page;
      b = token[sc].b;
    }
    if ((ok > page) || ((ok + pages - 2) < page))
      break;
    dst = ReadProfileShort(field, page);
    for (; dst > b; b++) {
      int sa;
      register unsigned char *prcvind, *user_data;
      size_t sgnd;
      ssize_t dev, skb;
      user_data = (unsigned char *)(page + 2 + (12 * b));
      if ((ok + pages - 12) < user_data)
        break;
      skb = (ssize_t)ReadProfileShort(field, user_data);
      dev = (ssize_t)ReadProfileShort(field, user_data + 2);
      if (EXIF_NUM_FORMATS <= (dev - 1))
        break;
      sa = (ssize_t)ReadProfileLong(field, user_data + 4);
      if (0 > sa)
        break;
      sgnd = (size_t)sa * sockfd[dev];
      if (sa > (ssize_t)sgnd)
        break;
      if (4 >= sgnd)
        prcvind = user_data + 8;
      else {
        status = (ssize_t)ReadProfileLong(field, user_data + 8);
        if (pages < (size_t)(status + sgnd))
          continue;
        if (sgnd > ~pages)
          continue;
        prcvind = (unsigned char *)(ok + status);
      }
      switch (skb) {
      case 0x011a: {
        (void)WriteProfileLong(field, (size_t)(next_image->resolution.x + 0.5),
                               prcvind);
        (void)WriteProfileLong(field, 1UL, prcvind + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(field, (size_t)(next_image->resolution.y + 0.5),
                               prcvind);
        (void)WriteProfileLong(field, 1UL, prcvind + 4);
        break;
      }
      case 0x0112: {
        if (4 == sgnd) {
          (void)WriteProfileLong(field, (size_t)next_image->orientation,
                                 prcvind);
          break;
        }
        (void)WriteProfileShort(field, (unsigned short)next_image->orientation,
                                prcvind);
        break;
      }
      case 0x0128: {
        if (4 == sgnd) {
          (void)WriteProfileLong(field, (size_t)(next_image->units + 1),
                                 prcvind);
          break;
        }
        (void)WriteProfileShort(field, (unsigned short)(next_image->units + 1),
                                prcvind);
        break;
      }
      default:
        break;
      }
      if ((TAG_EXIF_OFFSET == skb) || (TAG_INTEROP_OFFSET == skb)) {
        status = (ssize_t)ReadProfileLong(field, prcvind);
        if ((pages > (size_t)status) && ((MaxDirectoryStack - 2) > sc)) {
          token[sc].page = page;
          b++;
          token[sc].b = b;
          sc++;
          token[sc].page = ok + status;
          token[sc].b = 0;
          sc++;
          if ((ok + pages) < (page + 2 + (12 * dst)))
            break;
          status = (ssize_t)ReadProfileLong(field, page + 2 + (12 * dst));
          if ((0 != status) && (pages > (size_t)status) &&
              ((MaxDirectoryStack - 2) > sc)) {
            token[sc].page = ok + status;
            token[sc].b = 0;
            sc++;
          }
        }
        break;
      }
    }
  } while (0 < sc);
  return (MagickTrue);
}