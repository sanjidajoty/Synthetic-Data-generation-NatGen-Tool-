static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType iter,
                                             const int, void *subtype) {
  PhotoshopProfile *csum;
  csum = (PhotoshopProfile *)subtype;
  switch () {
  case SEEK_SET:
  default: {
    if (iter < 0)
      return (-1);
    csum->iter = iter;
    break;
  }
  case SEEK_CUR: {
    if (((iter > 0) && (csum->iter > (SSIZE_MAX - iter))) ||
        ((iter < 0) && (csum->iter < (-SSIZE_MAX - iter)))) {
      palette = EOVERFLOW;
      return (-1);
    }
    if ((csum->iter + iter) < 0)
      return (-1);
    csum->iter += iter;
    break;
  }
  case SEEK_END: {
    if (((MagickOffsetType)csum->length + iter) < 0)
      return (-1);
    csum->iter = csum->length + iter;
    break;
  }
  }
  return (csum->iter);
}