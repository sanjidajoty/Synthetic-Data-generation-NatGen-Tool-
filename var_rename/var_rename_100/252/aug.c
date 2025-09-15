MagickBooleanType SyncExifProfile(Image *old, StringInfo *ses) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *retval;
    size_t nb;
  } DirectoryInfo;
  DirectoryInfo quantum_type[MaxDirectoryStack];
  EndianType to;
  size_t nb, section, blue;
  ssize_t sdb_parent, substream, unknown3;
  static int rpx[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *retval, *host_call; /*
Set EXIF resolution tag.
*/
  section = GetStringInfoLength(ses);
  host_call = GetStringInfoDatum(ses);
  if (section < 16)
    return (MagickFalse);
  sdb_parent = (ssize_t)ReadProfileShort(LSBEndian, host_call);
  if ((sdb_parent != 0x4949) && (sdb_parent != 0x4D4D)) {
    while (section != 0) {
      if (ReadProfileByte(&host_call, &section) != 0x45)
        continue;
      if (ReadProfileByte(&host_call, &section) != 0x78)
        continue;
      if (ReadProfileByte(&host_call, &section) != 0x69)
        continue;
      if (ReadProfileByte(&host_call, &section) != 0x66)
        continue;
      if (ReadProfileByte(&host_call, &section) != 0x00)
        continue;
      if (ReadProfileByte(&host_call, &section) != 0x00)
        continue;
      break;
    }
    if (section < 16)
      return (MagickFalse);
    sdb_parent = (ssize_t)ReadProfileShort(LSBEndian, host_call);
  }
  to = LSBEndian;
  if (sdb_parent == 0x4949)
    to = LSBEndian;
  else if (sdb_parent == 0x4D4D)
    to = MSBEndian;
  else
    return (MagickFalse);
  if (ReadProfileShort(to, host_call + 2) != 0x002a)
    return (MagickFalse); /*
This the offset to the first IFD.
*/
  unknown3 = (ssize_t)ReadProfileLong(to, host_call + 4);
  if ((unknown3 < 0) || (size_t)unknown3 >= section)
    return (MagickFalse);
  retval = host_call + unknown3;
  substream = 0;
  nb = 0;
  do {
    if (substream > 0) {
      substream--;
      retval = quantum_type[substream].retval;
      nb = quantum_type[substream].nb;
    }
    if ((retval < host_call) || (retval > (host_call + section - 2)))
      break; /*
Determine how many entries there are in the current IFD.
*/
    blue = ReadProfileShort(to, retval);
    for (; nb < blue; nb++) {
      int resno;
      register unsigned char *opacity, *mode;
      size_t attr;
      ssize_t progress, trx0;
      mode = (unsigned char *)(retval + 2 + (12 * nb));
      if (mode > (host_call + section - 12))
        break; /* corrupt EXIF */
      trx0 = (ssize_t)ReadProfileShort(to, mode);
      progress = (ssize_t)ReadProfileShort(to, mode + 2);
      if ((progress - 1) >= EXIF_NUM_FORMATS)
        break;
      resno = (ssize_t)ReadProfileLong(to, mode + 4);
      if (resno < 0)
        break; /* corrupt EXIF */
      attr = (size_t)resno * rpx[progress];
      if ((ssize_t)attr < resno)
        break; /* prevent overflow */
      if (attr <= 4)
        opacity = mode + 8;
      else { /*
The directory entry contains an offset.
*/
        unknown3 = (ssize_t)ReadProfileLong(to, mode + 8);
        if ((size_t)(unknown3 + attr) > section)
          continue;
        if (~section < attr)
          continue; /* prevent overflow */
        opacity = (unsigned char *)(host_call + unknown3);
      }
      switch (trx0) {
      case 0x011a: {
        (void)WriteProfileLong(to, (size_t)(old->resolution.x + 0.5), opacity);
        (void)WriteProfileLong(to, 1UL, opacity + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(to, (size_t)(old->resolution.y + 0.5), opacity);
        (void)WriteProfileLong(to, 1UL, opacity + 4);
        break;
      }
      case 0x0112: {
        if (attr == 4) {
          (void)WriteProfileLong(to, (size_t)old->orientation, opacity);
          break;
        }
        (void)WriteProfileShort(to, (unsigned short)old->orientation, opacity);
        break;
      }
      case 0x0128: {
        if (attr == 4) {
          (void)WriteProfileLong(to, (size_t)(old->units + 1), opacity);
          break;
        }
        (void)WriteProfileShort(to, (unsigned short)(old->units + 1), opacity);
        break;
      }
      default:
        break;
      }
      if ((trx0 == TAG_EXIF_OFFSET) || (trx0 == TAG_INTEROP_OFFSET)) {
        unknown3 = (ssize_t)ReadProfileLong(to, opacity);
        if (((size_t)unknown3 < section) &&
            (substream < (MaxDirectoryStack - 2))) {
          quantum_type[substream].retval = retval;
          nb++;
          quantum_type[substream].nb = nb;
          substream++;
          quantum_type[substream].retval = host_call + unknown3;
          quantum_type[substream].nb = 0;
          substream++;
          if ((retval + 2 + (12 * blue)) > (host_call + section))
            break;
          unknown3 = (ssize_t)ReadProfileLong(to, retval + 2 + (12 * blue));
          if ((unknown3 != 0) && ((size_t)unknown3 < section) &&
              (substream < (MaxDirectoryStack - 2))) {
            quantum_type[substream].retval = host_call + unknown3;
            quantum_type[substream].nb = 0;
            substream++;
          }
        }
        break;
      }
    }
  } while (substream > 0);
  return (MagickTrue);
}