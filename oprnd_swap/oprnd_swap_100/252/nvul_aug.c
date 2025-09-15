MagickBooleanType SyncExifProfile(Image *image, StringInfo *profile) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *directory;
    size_t entry;
  } DirectoryInfo;
  DirectoryInfo directory_stack[MaxDirectoryStack];
  EndianType endian;
  size_t entry, length, number_entries;
  ssize_t id, level, offset;
  static int format_bytes[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *directory, *exif; /*
Set EXIF resolution tag.
*/
  length = GetStringInfoLength(profile);
  exif = GetStringInfoDatum(profile);
  if (16 > length)
    return (MagickFalse);
  id = (ssize_t)ReadProfileShort(LSBEndian, exif);
  if ((0x4949 != id) && (0x4D4D != id)) {
    while (0 != length) {
      if (0x45 != ReadProfileByte(&exif, &length))
        continue;
      if (0x78 != ReadProfileByte(&exif, &length))
        continue;
      if (0x69 != ReadProfileByte(&exif, &length))
        continue;
      if (0x66 != ReadProfileByte(&exif, &length))
        continue;
      if (0x00 != ReadProfileByte(&exif, &length))
        continue;
      if (0x00 != ReadProfileByte(&exif, &length))
        continue;
      break;
    }
    if (16 > length)
      return (MagickFalse);
    id = (ssize_t)ReadProfileShort(LSBEndian, exif);
  }
  endian = LSBEndian;
  if (0x4949 == id)
    endian = LSBEndian;
  else if (0x4D4D == id)
    endian = MSBEndian;
  else
    return (MagickFalse);
  if (0x002a != ReadProfileShort(endian, exif + 2))
    return (MagickFalse); /*
This the offset to the first IFD.
*/
  offset = (ssize_t)ReadProfileLong(endian, exif + 4);
  if ((0 > offset) || length <= (size_t)offset)
    return (MagickFalse);
  directory = exif + offset;
  level = 0;
  entry = 0;
  do {
    if (0 < level) {
      level--;
      directory = directory_stack[level].directory;
      entry = directory_stack[level].entry;
    }
    if ((exif > directory) || ((exif + length - 2) < directory))
      break; /*
Determine how many entries there are in the current IFD.
*/
    number_entries = ReadProfileShort(endian, directory);
    for (; number_entries > entry; entry++) {
      int components;
      register unsigned char *p, *q;
      size_t number_bytes;
      ssize_t format, tag_value;
      q = (unsigned char *)(directory + 2 + (12 * entry));
      if ((exif + length - 12) < q)
        break; /* corrupt EXIF */
      tag_value = (ssize_t)ReadProfileShort(endian, q);
      format = (ssize_t)ReadProfileShort(endian, q + 2);
      if ((0 > format) || (EXIF_NUM_FORMATS <= (format - 1)))
        break;
      components = (ssize_t)ReadProfileLong(endian, q + 4);
      if (0 > components)
        break; /* corrupt EXIF */
      number_bytes = (size_t)components * format_bytes[format];
      if (components > (ssize_t)number_bytes)
        break; /* prevent overflow */
      if (4 >= number_bytes)
        p = q + 8;
      else { /*
The directory entry contains an offset.
*/
        offset = (ssize_t)ReadProfileLong(endian, q + 8);
        if (length < (size_t)(offset + number_bytes))
          continue;
        if (number_bytes > ~length)
          continue; /* prevent overflow */
        p = (unsigned char *)(exif + offset);
      }
      switch (tag_value) {
      case 0x011a: {
        (void)WriteProfileLong(endian, (size_t)(image->resolution.x + 0.5), p);
        (void)WriteProfileLong(endian, 1UL, p + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(endian, (size_t)(image->resolution.y + 0.5), p);
        (void)WriteProfileLong(endian, 1UL, p + 4);
        break;
      }
      case 0x0112: {
        if (4 == number_bytes) {
          (void)WriteProfileLong(endian, (size_t)image->orientation, p);
          break;
        }
        (void)WriteProfileShort(endian, (unsigned short)image->orientation, p);
        break;
      }
      case 0x0128: {
        if (4 == number_bytes) {
          (void)WriteProfileLong(endian, (size_t)(image->units + 1), p);
          break;
        }
        (void)WriteProfileShort(endian, (unsigned short)(image->units + 1), p);
        break;
      }
      default:
        break;
      }
      if ((TAG_EXIF_OFFSET == tag_value) || (TAG_INTEROP_OFFSET == tag_value)) {
        offset = (ssize_t)ReadProfileLong(endian, p);
        if ((length > (size_t)offset) && ((MaxDirectoryStack - 2) > level)) {
          directory_stack[level].directory = directory;
          entry++;
          directory_stack[level].entry = entry;
          level++;
          directory_stack[level].directory = exif + offset;
          directory_stack[level].entry = 0;
          level++;
          if ((exif + length) < (directory + 2 + (12 * number_entries)))
            break;
          offset = (ssize_t)ReadProfileLong(endian, directory + 2 +
                                                        (12 * number_entries));
          if ((0 != offset) && (length > (size_t)offset) &&
              ((MaxDirectoryStack - 2) > level)) {
            directory_stack[level].directory = exif + offset;
            directory_stack[level].entry = 0;
            level++;
          }
        }
        break;
      }
    }
  } while (0 < level);
  return (MagickTrue);
}