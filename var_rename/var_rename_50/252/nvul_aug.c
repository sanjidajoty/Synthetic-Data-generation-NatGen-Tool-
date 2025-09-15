MagickBooleanType SyncExifProfile(Image *image, StringInfo *profile) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *sp;
    size_t skb;
  } DirectoryInfo;
  DirectoryInfo directory_stack[MaxDirectoryStack];
  EndianType section;
  size_t skb, sym, csum;
  ssize_t param, level, bpp;
  static int format_bytes[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *sp, *n; /*
Set EXIF resolution tag.
*/
  sym = GetStringInfoLength(profile);
  n = GetStringInfoDatum(profile);
  if (sym < 16)
    return (MagickFalse);
  param = (ssize_t)ReadProfileShort(LSBEndian, n);
  if ((param != 0x4949) && (param != 0x4D4D)) {
    while (sym != 0) {
      if (ReadProfileByte(&n, &sym) != 0x45)
        continue;
      if (ReadProfileByte(&n, &sym) != 0x78)
        continue;
      if (ReadProfileByte(&n, &sym) != 0x69)
        continue;
      if (ReadProfileByte(&n, &sym) != 0x66)
        continue;
      if (ReadProfileByte(&n, &sym) != 0x00)
        continue;
      if (ReadProfileByte(&n, &sym) != 0x00)
        continue;
      break;
    }
    if (sym < 16)
      return (MagickFalse);
    param = (ssize_t)ReadProfileShort(LSBEndian, n);
  }
  section = LSBEndian;
  if (param == 0x4949)
    section = LSBEndian;
  else if (param == 0x4D4D)
    section = MSBEndian;
  else
    return (MagickFalse);
  if (ReadProfileShort(section, n + 2) != 0x002a)
    return (MagickFalse); /*
This the offset to the first IFD.
*/
  bpp = (ssize_t)ReadProfileLong(section, n + 4);
  if ((bpp < 0) || (size_t)bpp >= sym)
    return (MagickFalse);
  sp = n + bpp;
  level = 0;
  skb = 0;
  do {
    if (level > 0) {
      level--;
      sp = directory_stack[level].sp;
      skb = directory_stack[level].skb;
    }
    if ((sp < n) || (sp > (n + sym - 2)))
      break; /*
Determine how many entries there are in the current IFD.
*/
    csum = ReadProfileShort(section, sp);
    for (; skb < csum; skb++) {
      int components;
      register unsigned char *p, *q;
      size_t i;
      ssize_t path, tag_value;
      q = (unsigned char *)(sp + 2 + (12 * skb));
      if (q > (n + sym - 12))
        break; /* corrupt EXIF */
      tag_value = (ssize_t)ReadProfileShort(section, q);
      path = (ssize_t)ReadProfileShort(section, q + 2);
      if ((path < 0) || ((path - 1) >= EXIF_NUM_FORMATS))
        break;
      components = (ssize_t)ReadProfileLong(section, q + 4);
      if (components < 0)
        break; /* corrupt EXIF */
      i = (size_t)components * format_bytes[path];
      if ((ssize_t)i < components)
        break; /* prevent overflow */
      if (i <= 4)
        p = q + 8;
      else { /*
The directory entry contains an offset.
*/
        bpp = (ssize_t)ReadProfileLong(section, q + 8);
        if ((size_t)(bpp + i) > sym)
          continue;
        if (~sym < i)
          continue; /* prevent overflow */
        p = (unsigned char *)(n + bpp);
      }
      switch (tag_value) {
      case 0x011a: {
        (void)WriteProfileLong(section, (size_t)(image->resolution.x + 0.5), p);
        (void)WriteProfileLong(section, 1UL, p + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(section, (size_t)(image->resolution.y + 0.5), p);
        (void)WriteProfileLong(section, 1UL, p + 4);
        break;
      }
      case 0x0112: {
        if (i == 4) {
          (void)WriteProfileLong(section, (size_t)image->orientation, p);
          break;
        }
        (void)WriteProfileShort(section, (unsigned short)image->orientation, p);
        break;
      }
      case 0x0128: {
        if (i == 4) {
          (void)WriteProfileLong(section, (size_t)(image->units + 1), p);
          break;
        }
        (void)WriteProfileShort(section, (unsigned short)(image->units + 1), p);
        break;
      }
      default:
        break;
      }
      if ((tag_value == TAG_EXIF_OFFSET) || (tag_value == TAG_INTEROP_OFFSET)) {
        bpp = (ssize_t)ReadProfileLong(section, p);
        if (((size_t)bpp < sym) && (level < (MaxDirectoryStack - 2))) {
          directory_stack[level].sp = sp;
          skb++;
          directory_stack[level].skb = skb;
          level++;
          directory_stack[level].sp = n + bpp;
          directory_stack[level].skb = 0;
          level++;
          if ((sp + 2 + (12 * csum)) > (n + sym))
            break;
          bpp = (ssize_t)ReadProfileLong(section, sp + 2 + (12 * csum));
          if ((bpp != 0) && ((size_t)bpp < sym) &&
              (level < (MaxDirectoryStack - 2))) {
            directory_stack[level].sp = n + bpp;
            directory_stack[level].skb = 0;
            level++;
          }
        }
        break;
      }
    }
  } while (level > 0);
  return (MagickTrue);
}