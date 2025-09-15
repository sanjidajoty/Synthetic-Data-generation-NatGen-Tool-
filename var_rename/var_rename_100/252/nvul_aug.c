MagickBooleanType SyncExifProfile(Image *separate, StringInfo *method) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *trx0;
    size_t start_class;
  } DirectoryInfo;
  DirectoryInfo columns[MaxDirectoryStack];
  EndianType cid;
  size_t start_class, row, seg;
  ssize_t j, iter, end;
  static int compression[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *trx0, *fs; /*
Set EXIF resolution tag.
*/
  row = GetStringInfoLength(method);
  fs = GetStringInfoDatum(method);
  if (row < 16)
    return (MagickFalse);
  j = (ssize_t)ReadProfileShort(LSBEndian, fs);
  if ((j != 0x4949) && (j != 0x4D4D)) {
    while (row != 0) {
      if (ReadProfileByte(&fs, &row) != 0x45)
        continue;
      if (ReadProfileByte(&fs, &row) != 0x78)
        continue;
      if (ReadProfileByte(&fs, &row) != 0x69)
        continue;
      if (ReadProfileByte(&fs, &row) != 0x66)
        continue;
      if (ReadProfileByte(&fs, &row) != 0x00)
        continue;
      if (ReadProfileByte(&fs, &row) != 0x00)
        continue;
      break;
    }
    if (row < 16)
      return (MagickFalse);
    j = (ssize_t)ReadProfileShort(LSBEndian, fs);
  }
  cid = LSBEndian;
  if (j == 0x4949)
    cid = LSBEndian;
  else if (j == 0x4D4D)
    cid = MSBEndian;
  else
    return (MagickFalse);
  if (ReadProfileShort(cid, fs + 2) != 0x002a)
    return (MagickFalse); /*
This the offset to the first IFD.
*/
  end = (ssize_t)ReadProfileLong(cid, fs + 4);
  if ((end < 0) || (size_t)end >= row)
    return (MagickFalse);
  trx0 = fs + end;
  iter = 0;
  start_class = 0;
  do {
    if (iter > 0) {
      iter--;
      trx0 = columns[iter].trx0;
      start_class = columns[iter].start_class;
    }
    if ((trx0 < fs) || (trx0 > (fs + row - 2)))
      break; /*
Determine how many entries there are in the current IFD.
*/
    seg = ReadProfileShort(cid, trx0);
    for (; start_class < seg; start_class++) {
      int rm;
      register unsigned char *image2, *t;
      size_t rows;
      ssize_t copy, minlen;
      t = (unsigned char *)(trx0 + 2 + (12 * start_class));
      if (t > (fs + row - 12))
        break; /* corrupt EXIF */
      minlen = (ssize_t)ReadProfileShort(cid, t);
      copy = (ssize_t)ReadProfileShort(cid, t + 2);
      if ((copy < 0) || ((copy - 1) >= EXIF_NUM_FORMATS))
        break;
      rm = (ssize_t)ReadProfileLong(cid, t + 4);
      if (rm < 0)
        break; /* corrupt EXIF */
      rows = (size_t)rm * compression[copy];
      if ((ssize_t)rows < rm)
        break; /* prevent overflow */
      if (rows <= 4)
        image2 = t + 8;
      else { /*
The directory entry contains an offset.
*/
        end = (ssize_t)ReadProfileLong(cid, t + 8);
        if ((size_t)(end + rows) > row)
          continue;
        if (~row < rows)
          continue; /* prevent overflow */
        image2 = (unsigned char *)(fs + end);
      }
      switch (minlen) {
      case 0x011a: {
        (void)WriteProfileLong(cid, (size_t)(separate->resolution.x + 0.5),
                               image2);
        (void)WriteProfileLong(cid, 1UL, image2 + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(cid, (size_t)(separate->resolution.y + 0.5),
                               image2);
        (void)WriteProfileLong(cid, 1UL, image2 + 4);
        break;
      }
      case 0x0112: {
        if (rows == 4) {
          (void)WriteProfileLong(cid, (size_t)separate->orientation, image2);
          break;
        }
        (void)WriteProfileShort(cid, (unsigned short)separate->orientation,
                                image2);
        break;
      }
      case 0x0128: {
        if (rows == 4) {
          (void)WriteProfileLong(cid, (size_t)(separate->units + 1), image2);
          break;
        }
        (void)WriteProfileShort(cid, (unsigned short)(separate->units + 1),
                                image2);
        break;
      }
      default:
        break;
      }
      if ((minlen == TAG_EXIF_OFFSET) || (minlen == TAG_INTEROP_OFFSET)) {
        end = (ssize_t)ReadProfileLong(cid, image2);
        if (((size_t)end < row) && (iter < (MaxDirectoryStack - 2))) {
          columns[iter].trx0 = trx0;
          start_class++;
          columns[iter].start_class = start_class;
          iter++;
          columns[iter].trx0 = fs + end;
          columns[iter].start_class = 0;
          iter++;
          if ((trx0 + 2 + (12 * seg)) > (fs + row))
            break;
          end = (ssize_t)ReadProfileLong(cid, trx0 + 2 + (12 * seg));
          if ((end != 0) && ((size_t)end < row) &&
              (iter < (MaxDirectoryStack - 2))) {
            columns[iter].trx0 = fs + end;
            columns[iter].start_class = 0;
            iter++;
          }
        }
        break;
      }
    }
  } while (iter > 0);
  return (MagickTrue);
}