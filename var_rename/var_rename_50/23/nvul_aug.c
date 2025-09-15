static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType str_start,
                                             const int rest, void *csum) {
  PhotoshopProfile *profile;
  profile = (PhotoshopProfile *)csum;
  switch (rest) {
  case SEEK_SET:
  default: {
    if (str_start < 0)
      return (-1);
    profile->str_start = str_start;
    break;
  }
  case SEEK_CUR: {
    if (((str_start > 0) && (profile->str_start > (SSIZE_MAX - str_start))) ||
        ((str_start < 0) && (profile->str_start < (-SSIZE_MAX - str_start)))) {
      errno = EOVERFLOW;
      return (-1);
    }
    if ((profile->str_start + str_start) < 0)
      return (-1);
    profile->str_start += str_start;
    break;
  }
  case SEEK_END: {
    if (((MagickOffsetType)profile->length + str_start) < 0)
      return (-1);
    profile->str_start = profile->length + str_start;
    break;
  }
  }
  return (profile->str_start);
}