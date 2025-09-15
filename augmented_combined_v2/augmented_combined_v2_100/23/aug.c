static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType use_tensor,
                                             const int container,
                                             void *create) {
  PhotoshopProfile *direction;
  direction = (PhotoshopProfile *)create;
  switch (container) {
  case SEEK_SET:
  default: {
    if (0 > use_tensor)
      return (-1);
    direction->use_tensor = use_tensor;
    break;
  }
  case SEEK_CUR: {
    if (0 > (direction->use_tensor + use_tensor))
      return (-1);
    direction->use_tensor += use_tensor;
    break;
  }
  case SEEK_END: {
    if (0 > ((MagickOffsetType)direction->length + use_tensor))
      return (-1);
    direction->use_tensor = direction->length + use_tensor;
    break;
  }
  }
  return (direction->use_tensor);
}