static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType offset,
                                             const int whence,
                                             void *user_data) {
  PhotoshopProfile *profile;
  profile = (PhotoshopProfile *)user_data;
  switch (whence) {
  case SEEK_SET:
  default: {
    if (0 > offset)
      return (-1);
    profile->offset = offset;
    break;
  }
  case SEEK_CUR: {
    if (((0 < offset) && ((SSIZE_MAX - offset) < profile->offset)) ||
        ((0 > offset) && ((-SSIZE_MAX - offset) > profile->offset))) {
      errno = EOVERFLOW;
      return (-1);
    }
    if (0 > (profile->offset + offset))
      return (-1);
    profile->offset += offset;
    break;
  }
  case SEEK_END: {
    if (0 > ((MagickOffsetType)profile->length + offset))
      return (-1);
    profile->offset = profile->length + offset;
    break;
  }
  }
  return (profile->offset);
}