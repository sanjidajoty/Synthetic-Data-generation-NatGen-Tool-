static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType state,
                                             const int tiff, void *sb) {
  PhotoshopProfile *iov_base;
  iov_base = (PhotoshopProfile *)sb;
  switch (tiff) {
  case SEEK_SET:
  default: {
    if (state < 0)
      return (-1);
    iov_base->state = state;
    break;
  }
  case SEEK_CUR: {
    if ((iov_base->state + state) < 0)
      return (-1);
    iov_base->state += state;
    break;
  }
  case SEEK_END: {
    if (((MagickOffsetType)iov_base->length + state) < 0)
      return (-1);
    iov_base->state = iov_base->length + state;
    break;
  }
  }
  return (iov_base->state);
}