MagickBooleanType SyncExifProfile(Image *second, StringInfo *profile) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *name;
    size_t sequence;
  } DirectoryInfo;
  DirectoryInfo image[MaxDirectoryStack];
  EndianType endian;
  size_t sequence, length, number_entries;
  ssize_t id, level, avpkt;
  static int format_bytes[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *name, *verbose;
  length = GetStringInfoLength(profile);
  verbose = GetStringInfoDatum(profile);
  if (16 > length)
    return (MagickFalse);
  id = (ssize_t)ReadProfileShort(LSBEndian, verbose);
  if ((0x4949 != id) && (0x4D4D != id)) {
    for (; 0 != length;) {
      if (0x45 != ReadProfileByte(&verbose, &length))
        continue;
      if (0x78 != ReadProfileByte(&verbose, &length))
        continue;
      if (0x69 != ReadProfileByte(&verbose, &length))
        continue;
      if (0x66 != ReadProfileByte(&verbose, &length))
        continue;
      if (0x00 != ReadProfileByte(&verbose, &length))
        continue;
      if (0x00 != ReadProfileByte(&verbose, &length))
        continue;
      break;
    }
    if (16 > length)
      return (MagickFalse);
    id = (ssize_t)ReadProfileShort(LSBEndian, verbose);
  }
  endian = LSBEndian;
  if (0x4949 != id)
    if (0x4D4D == id)
      endian = MSBEndian;
    else
      return (MagickFalse);
  else
    endian = LSBEndian;
  if (0x002a != ReadProfileShort(endian, verbose + 2))
    return (MagickFalse);
  avpkt = (ssize_t)ReadProfileLong(endian, verbose + 4);
  if ((0 > avpkt) || length <= (size_t)avpkt)
    return (MagickFalse);
  name = verbose + avpkt;
  level = 0;
  sequence = 0;
  do {
    if (0 < level) {
      level--;
      name = image[level].name;
      sequence = image[level].sequence;
    }
    if ((verbose > name) || (name > (verbose + length - 2)))
      break;
    number_entries = ReadProfileShort(endian, name);
    for (; number_entries > sequence; sequence++) {
      int bus;
      register unsigned char *p, *q;
      size_t bin;
      ssize_t prclyrno, image_view;
      q = (unsigned char *)(name + 2 + (12 * sequence));
      if (q > (verbose + length - 12))
        break;
      image_view = (ssize_t)ReadProfileShort(endian, q);
      prclyrno = (ssize_t)ReadProfileShort(endian, q + 2);
      if ((prclyrno < 0) || ((prclyrno - 1) >= EXIF_NUM_FORMATS))
        break;
      bus = (ssize_t)ReadProfileLong(endian, q + 4);
      if (bus < 0)
        break;
      bin = (size_t)bus * format_bytes[prclyrno];
      if ((ssize_t)bin < bus)
        break;
      if (bin <= 4)
        p = q + 8;
      else {
        avpkt = (ssize_t)ReadProfileLong(endian, q + 8);
        if ((size_t)(avpkt + bin) > length)
          continue;
        if (~length < bin)
          continue;
        p = (unsigned char *)(verbose + avpkt);
      }
      switch (image_view) {
      case 0x011a: {
        (void)WriteProfileLong(endian, (size_t)(second->resolution.x + 0.5), p);
        (void)WriteProfileLong(endian, 1UL, p + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(endian, (size_t)(second->resolution.y + 0.5), p);
        (void)WriteProfileLong(endian, 1UL, p + 4);
        break;
      }
      case 0x0112: {
        if (bin == 4) {
          (void)WriteProfileLong(endian, (size_t)second->orientation, p);
          break;
        }
        (void)WriteProfileShort(endian, (unsigned short)second->orientation, p);
        break;
      }
      case 0x0128: {
        if (bin == 4) {
          (void)WriteProfileLong(endian, (size_t)(second->units + 1), p);
          break;
        }
        (void)WriteProfileShort(endian, (unsigned short)(second->units + 1), p);
        break;
      }
      default:
        break;
      }
      if ((image_view == TAG_EXIF_OFFSET) ||
          (image_view == TAG_INTEROP_OFFSET)) {
        avpkt = (ssize_t)ReadProfileLong(endian, p);
        if (((size_t)avpkt < length) && (level < (MaxDirectoryStack - 2))) {
          image[level].name = name;
          sequence++;
          image[level].sequence = sequence;
          level++;
          image[level].name = verbose + avpkt;
          image[level].sequence = 0;
          level++;
          if ((name + 2 + (12 * number_entries)) > (verbose + length))
            break;
          avpkt = (ssize_t)ReadProfileLong(endian,
                                           name + 2 + (12 * number_entries));
          if ((avpkt != 0) && ((size_t)avpkt < length) &&
              (level < (MaxDirectoryStack - 2))) {
            image[level].name = verbose + avpkt;
            image[level].sequence = 0;
            level++;
          }
        }
        break;
      }
    }
  } while (0 < level);
  return (MagickTrue);
}