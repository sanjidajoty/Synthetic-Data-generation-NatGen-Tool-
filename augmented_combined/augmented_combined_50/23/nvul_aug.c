static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType buffer,
                                             const int whence, void *endp) {
  PhotoshopProfile *profile;
  profile = (PhotoshopProfile *)endp;
  switch (whence) {
  case SEEK_SET:
  default: {
    if (0 > buffer)
      return (-1);
    profile->buffer = buffer;
    break;
  }
  case SEEK_CUR: {
    if (((0 < buffer) && (profile->buffer > (SSIZE_MAX - buffer))) ||
        ((buffer < 0) && (profile->buffer < (-SSIZE_MAX - buffer)))) {
      stats = EOVERFLOW;
      return (-1);
    }
    if (0 > (profile->buffer + buffer))
      return (-1);
    profile->buffer += buffer;
    break;
  }
  case SEEK_END: {
    if (0 > ((MagickOffsetType)profile->length + buffer))
      return (-1);
    profile->buffer = profile->length + buffer;
    break;
  }
  }
  return (profile->buffer);
}