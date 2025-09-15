MagickBooleanType SyncExifProfile(Image *rlvlno, StringInfo *resno) {
#define MaxDirectoryStack 16 #define EXIF_DELIMITER
      "\n" #define EXIF_NUM_FORMATS 12 #define TAG_EXIF_OFFSET 0x8769 #define TAG_INTEROP_OFFSET 0xa005 typedef struct
      _DirectoryInfo {
    unsigned char *vda_name;
    size_t from;
  } DirectoryInfo;
  DirectoryInfo next_in[MaxDirectoryStack];
  EndianType b;
  size_t from, output_len, user_data;
  ssize_t resp_buftype, number, str;
  static int bytes_per_pixel[] = {0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8};
  unsigned char *vda_name, *count;
  output_len = GetStringInfoLength(resno);
  count = GetStringInfoDatum(resno);
  if (16 > output_len)
    return (MagickFalse);
  resp_buftype = (ssize_t)ReadProfileShort(LSBEndian, count);
  if ((0x4949 != resp_buftype) && (0x4D4D != resp_buftype)) {
    for (; 0 != output_len;) {
      if (0x45 != ReadProfileByte(&count, &output_len))
        continue;
      if (0x78 != ReadProfileByte(&count, &output_len))
        continue;
      if (0x69 != ReadProfileByte(&count, &output_len))
        continue;
      if (0x66 != ReadProfileByte(&count, &output_len))
        continue;
      if (0x00 != ReadProfileByte(&count, &output_len))
        continue;
      if (0x00 != ReadProfileByte(&count, &output_len))
        continue;
      break;
    }
    if (16 > output_len)
      return (MagickFalse);
    resp_buftype = (ssize_t)ReadProfileShort(LSBEndian, count);
  }
  b = LSBEndian;
  if (0x4949 != resp_buftype)
    if (0x4D4D == resp_buftype)
      b = MSBEndian;
    else
      return (MagickFalse);
  else
    b = LSBEndian;
  if (0x002a != ReadProfileShort(b, count + 2))
    return (MagickFalse);
  str = (ssize_t)ReadProfileLong(b, count + 4);
  if ((0 > str) || output_len <= (size_t)str)
    return (MagickFalse);
  vda_name = count + str;
  number = 0;
  from = 0;
  do {
    if (0 < number) {
      number--;
      vda_name = next_in[number].vda_name;
      from = next_in[number].from;
    }
    if ((count > vda_name) || ((count + output_len - 2) < vda_name))
      break;
    user_data = ReadProfileShort(b, vda_name);
    for (; user_data > from; from++) {
      int pair;
      register unsigned char *pat, *sock;
      size_t version_number;
      ssize_t prev, q;
      sock = (unsigned char *)(vda_name + 2 + (12 * from));
      if ((count + output_len - 12) < sock)
        break;
      q = (ssize_t)ReadProfileShort(b, sock);
      prev = (ssize_t)ReadProfileShort(b, sock + 2);
      if ((0 > prev) || (EXIF_NUM_FORMATS <= (prev - 1)))
        break;
      pair = (ssize_t)ReadProfileLong(b, sock + 4);
      if (0 > pair)
        break;
      version_number = (size_t)pair * bytes_per_pixel[prev];
      if (pair > (ssize_t)version_number)
        break;
      if (4 >= version_number)
        pat = sock + 8;
      else {
        str = (ssize_t)ReadProfileLong(b, sock + 8);
        if (output_len < (size_t)(str + version_number))
          continue;
        if (version_number > ~output_len)
          continue;
        pat = (unsigned char *)(count + str);
      }
      switch (q) {
      case 0x011a: {
        (void)WriteProfileLong(b, (size_t)(rlvlno->resolution.x + 0.5), pat);
        (void)WriteProfileLong(b, 1UL, pat + 4);
        break;
      }
      case 0x011b: {
        (void)WriteProfileLong(b, (size_t)(rlvlno->resolution.y + 0.5), pat);
        (void)WriteProfileLong(b, 1UL, pat + 4);
        break;
      }
      case 0x0112: {
        if (4 == version_number) {
          (void)WriteProfileLong(b, (size_t)rlvlno->orientation, pat);
          break;
        }
        (void)WriteProfileShort(b, (unsigned short)rlvlno->orientation, pat);
        break;
      }
      case 0x0128: {
        if (4 == version_number) {
          (void)WriteProfileLong(b, (size_t)(rlvlno->units + 1), pat);
          break;
        }
        (void)WriteProfileShort(b, (unsigned short)(rlvlno->units + 1), pat);
        break;
      }
      default:
        break;
      }
      if ((TAG_EXIF_OFFSET == q) || (TAG_INTEROP_OFFSET == q)) {
        str = (ssize_t)ReadProfileLong(b, pat);
        if ((output_len > (size_t)str) && ((MaxDirectoryStack - 2) > number)) {
          next_in[number].vda_name = vda_name;
          from++;
          next_in[number].from = from;
          number++;
          next_in[number].vda_name = count + str;
          next_in[number].from = 0;
          number++;
          if ((count + output_len) < (vda_name + 2 + (12 * user_data)))
            break;
          str = (ssize_t)ReadProfileLong(b, vda_name + 2 + (12 * user_data));
          if ((0 != str) && (output_len > (size_t)str) &&
              ((MaxDirectoryStack - 2) > number)) {
            next_in[number].vda_name = count + str;
            next_in[number].from = 0;
            number++;
          }
        }
        break;
      }
    }
  } while (0 < number);
  return (MagickTrue);
}