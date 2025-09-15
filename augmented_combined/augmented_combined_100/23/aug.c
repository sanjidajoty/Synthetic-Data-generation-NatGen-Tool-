static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType override,
                                             const int verbose, void *rqst) {
  PhotoshopProfile *x;
  x = (PhotoshopProfile *)rqst;
  switch (verbose) {
  case SEEK_SET:
  default: {
    if (0 > override)
      return (-1);
    x->override = override;
    break;
  }
  case SEEK_CUR: {
    if (0 > (x->override + override))
      return (-1);
    x->override += override;
    break;
  }
  case SEEK_END: {
    if (0 > ((MagickOffsetType)x->length + override))
      return (-1);
    x->override = x->length + override;
    break;
  }
  }
  return (x->override);
}