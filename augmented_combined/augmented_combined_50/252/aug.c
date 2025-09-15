MagickBooleanType SyncExifProfile(Image *image, StringInfo *args) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *directory;
    size_t pixel_info;
  } DirectoryInfo;
  DirectoryInfo sdb[MaxDirectoryStack];
  EndianType endian;
  size_t pixel_info, insn, number_entries;
  ssize_t id, nbytes, offset;
  static int format_bytes[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *directory, *exif;
  insn = GetStringInfoLength(args);
  exif = GetStringInfoDatum(args);
  if (16 > insn)
    return (MagickFalse);
  id = (ssize_t)ReadProfileShort(LSBEndian, exif);
  if ((0x4949 != id) && (0x4D4D != id)) {
    for (; 0 != insn;) {
      if (0x45 != ReadProfileByte(&exif, &insn))
        continue;
      if (0x78 != ReadProfileByte(&exif, &insn))
        continue;
      if (0x69 != ReadProfileByte(&exif, &insn))
        continue;
      if (0x66 != ReadProfileByte(&exif, &insn))
        continue;
      if (0x00 != ReadProfileByte(&exif, &insn))
        continue;
      if (0x00 != ReadProfileByte(&exif, &insn))
        continue;
      break;
    }
    if (16 > insn)
      return (MagickFalse);
    id = (ssize_t)ReadProfileShort(LSBEndian, exif);
  }
  endian = LSBEndian;
  if (0x4949 != id)
    if (0x4D4D == id)
      endian = MSBEndian;
    else
      return (MagickFalse);
  else
    endian = LSBEndian;
  if (0x002a != ReadProfileShort(endian, exif + 2))
    return (MagickFalse);
  offset = (ssize_t)ReadProfileLong(endian, exif + 4);
  if ((0 > offset) || insn <= (size_t)offset)
    return (MagickFalse);
  directory = exif + offset;
  nbytes = 0;
  pixel_info = 0;
  do {
    if (0 < nbytes) {
      nbytes--;
      directory = sdb[nbytes].directory;
      pixel_info = sdb[nbytes].pixel_info;
    }
    if ((directory < exif) || (directory > (exif + insn - 2)))
      break;
    number_entries = ReadProfileShort(endian, directory);
    for (; number_entries > pixel_info; pixel_info++) {
      int old;
      register unsigned char *noff, *rv;
      size_t number_bytes;
      ssize_t stride, ms;
      rv = (unsigned char *)(directory + 2 + (12 * pixel_info));
      if (rv > (exif + insn - 12))
        break;
      ms = (ssize_t)ReadProfileShort(endian, rv);
      stride = (ssize_t)ReadProfileShort(endian, rv + 2);
      if ((stride - 1) >= EXIF_NUM_FORMATS)
        break;
      old = (ssize_t)ReadProfileLong(endian, rv + 4);
      if (old < 0)
        break;
      number_bytes = (size_t)old * format_bytes[stride];
      if ((ssize_t)number_bytes < old)
        break;
      if (number_bytes <= 4)
        noff = rv + 8;
      else {
        offset = (ssize_t)ReadProfileLong(endian, rv + 8);
        if ((size_t)(offset + number_bytes) > insn)
          continue;
        if (~insn < number_bytes)
          continue;
        noff = (unsigned char *)(exif + offset);
      }
      switch (ms) {
      case 0x011a: {
        (void)WriteProfileLong(endian, (size_t)(image->resolution.x + 0.5),
                               noff);
        (void)WriteProfileLong(endian, 1UL, noff + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(endian, (size_t)(image->resolution.y + 0.5),
                               noff);
        (void)WriteProfileLong(endian, 1UL, noff + 4);
        break;
      }
      case 0x0112: {
        if (number_bytes == 4) {
          (void)WriteProfileLong(endian, (size_t)image->orientation, noff);
          break;
        }
        (void)WriteProfileShort(endian, (unsigned short)image->orientation,
                                noff);
        break;
      }
      case 0x0128: {
        if (number_bytes == 4) {
          (void)WriteProfileLong(endian, (size_t)(image->units + 1), noff);
          break;
        }
        (void)WriteProfileShort(endian, (unsigned short)(image->units + 1),
                                noff);
        break;
      }
      default:
        break;
      }
      if ((ms == TAG_EXIF_OFFSET) || (ms == TAG_INTEROP_OFFSET)) {
        offset = (ssize_t)ReadProfileLong(endian, noff);
        if (((size_t)offset < insn) && (nbytes < (MaxDirectoryStack - 2))) {
          sdb[nbytes].directory = directory;
          pixel_info++;
          sdb[nbytes].pixel_info = pixel_info;
          nbytes++;
          sdb[nbytes].directory = exif + offset;
          sdb[nbytes].pixel_info = 0;
          nbytes++;
          if ((directory + 2 + (12 * number_entries)) > (exif + insn))
            break;
          offset = (ssize_t)ReadProfileLong(endian, directory + 2 +
                                                        (12 * number_entries));
          if ((offset != 0) && ((size_t)offset < insn) &&
              (nbytes < (MaxDirectoryStack - 2))) {
            sdb[nbytes].directory = exif + offset;
            sdb[nbytes].pixel_info = 0;
            nbytes++;
          }
        }
        break;
      }
    }
  } while (0 < nbytes);
  return (MagickTrue);
}