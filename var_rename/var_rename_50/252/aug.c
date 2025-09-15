MagickBooleanType SyncExifProfile(Image *image, StringInfo *profile) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *state;
    size_t entry;
  } DirectoryInfo;
  DirectoryInfo directory_stack[MaxDirectoryStack];
  EndianType rpx;
  size_t entry, length, avail_in;
  ssize_t id, level, start_class;
  static int verdef[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *state, *rt; /*
Set EXIF resolution tag.
*/
  length = GetStringInfoLength(profile);
  rt = GetStringInfoDatum(profile);
  if (length < 16)
    return (MagickFalse);
  id = (ssize_t)ReadProfileShort(LSBEndian, rt);
  if ((id != 0x4949) && (id != 0x4D4D)) {
    while (length != 0) {
      if (ReadProfileByte(&rt, &length) != 0x45)
        continue;
      if (ReadProfileByte(&rt, &length) != 0x78)
        continue;
      if (ReadProfileByte(&rt, &length) != 0x69)
        continue;
      if (ReadProfileByte(&rt, &length) != 0x66)
        continue;
      if (ReadProfileByte(&rt, &length) != 0x00)
        continue;
      if (ReadProfileByte(&rt, &length) != 0x00)
        continue;
      break;
    }
    if (length < 16)
      return (MagickFalse);
    id = (ssize_t)ReadProfileShort(LSBEndian, rt);
  }
  rpx = LSBEndian;
  if (id == 0x4949)
    rpx = LSBEndian;
  else if (id == 0x4D4D)
    rpx = MSBEndian;
  else
    return (MagickFalse);
  if (ReadProfileShort(rpx, rt + 2) != 0x002a)
    return (MagickFalse); /*
This the offset to the first IFD.
*/
  start_class = (ssize_t)ReadProfileLong(rpx, rt + 4);
  if ((start_class < 0) || (size_t)start_class >= length)
    return (MagickFalse);
  state = rt + start_class;
  level = 0;
  entry = 0;
  do {
    if (level > 0) {
      level--;
      state = directory_stack[level].state;
      entry = directory_stack[level].entry;
    }
    if ((state < rt) || (state > (rt + length - 2)))
      break; /*
Determine how many entries there are in the current IFD.
*/
    avail_in = ReadProfileShort(rpx, state);
    for (; entry < avail_in; entry++) {
      int components;
      register unsigned char *p, *q;
      size_t rotated_image;
      ssize_t image2, s_len;
      q = (unsigned char *)(state + 2 + (12 * entry));
      if (q > (rt + length - 12))
        break; /* corrupt EXIF */
      s_len = (ssize_t)ReadProfileShort(rpx, q);
      image2 = (ssize_t)ReadProfileShort(rpx, q + 2);
      if ((image2 - 1) >= EXIF_NUM_FORMATS)
        break;
      components = (ssize_t)ReadProfileLong(rpx, q + 4);
      if (components < 0)
        break; /* corrupt EXIF */
      rotated_image = (size_t)components * verdef[image2];
      if ((ssize_t)rotated_image < components)
        break; /* prevent overflow */
      if (rotated_image <= 4)
        p = q + 8;
      else { /*
The directory entry contains an offset.
*/
        start_class = (ssize_t)ReadProfileLong(rpx, q + 8);
        if ((size_t)(start_class + rotated_image) > length)
          continue;
        if (~length < rotated_image)
          continue; /* prevent overflow */
        p = (unsigned char *)(rt + start_class);
      }
      switch (s_len) {
      case 0x011a: {
        (void)WriteProfileLong(rpx, (size_t)(image->resolution.x + 0.5), p);
        (void)WriteProfileLong(rpx, 1UL, p + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(rpx, (size_t)(image->resolution.y + 0.5), p);
        (void)WriteProfileLong(rpx, 1UL, p + 4);
        break;
      }
      case 0x0112: {
        if (rotated_image == 4) {
          (void)WriteProfileLong(rpx, (size_t)image->orientation, p);
          break;
        }
        (void)WriteProfileShort(rpx, (unsigned short)image->orientation, p);
        break;
      }
      case 0x0128: {
        if (rotated_image == 4) {
          (void)WriteProfileLong(rpx, (size_t)(image->units + 1), p);
          break;
        }
        (void)WriteProfileShort(rpx, (unsigned short)(image->units + 1), p);
        break;
      }
      default:
        break;
      }
      if ((s_len == TAG_EXIF_OFFSET) || (s_len == TAG_INTEROP_OFFSET)) {
        start_class = (ssize_t)ReadProfileLong(rpx, p);
        if (((size_t)start_class < length) &&
            (level < (MaxDirectoryStack - 2))) {
          directory_stack[level].state = state;
          entry++;
          directory_stack[level].entry = entry;
          level++;
          directory_stack[level].state = rt + start_class;
          directory_stack[level].entry = 0;
          level++;
          if ((state + 2 + (12 * avail_in)) > (rt + length))
            break;
          start_class =
              (ssize_t)ReadProfileLong(rpx, state + 2 + (12 * avail_in));
          if ((start_class != 0) && ((size_t)start_class < length) &&
              (level < (MaxDirectoryStack - 2))) {
            directory_stack[level].state = rt + start_class;
            directory_stack[level].entry = 0;
            level++;
          }
        }
        break;
      }
    }
  } while (level > 0);
  return (MagickTrue);
}