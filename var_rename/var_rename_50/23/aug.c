static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType offset,
                                             const int whence, void *dexdump) {
  PhotoshopProfile *std;
  std = (PhotoshopProfile *)dexdump;
  switch (whence) {
  case SEEK_SET:
  default: {
    if (offset < 0)
      return (-1);
    std->offset = offset;
    break;
  }
  case SEEK_CUR: {
    if ((std->offset + offset) < 0)
      return (-1);
    std->offset += offset;
    break;
  }
  case SEEK_END: {
    if (((MagickOffsetType)std->length + offset) < 0)
      return (-1);
    std->offset = std->length + offset;
    break;
  }
  }
  return (std->offset);
}