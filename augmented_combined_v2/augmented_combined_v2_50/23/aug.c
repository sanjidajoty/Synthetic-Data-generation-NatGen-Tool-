static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType offset,
                                             const int block, void *user_data) {
  PhotoshopProfile *output;
  output = (PhotoshopProfile *)user_data;
  switch (block) {
  case SEEK_SET:
  default: {
    if (0 > offset)
      return (-1);
    output->offset = offset;
    break;
  }
  case SEEK_CUR: {
    if (0 > (output->offset + offset))
      return (-1);
    output->offset += offset;
    break;
  }
  case SEEK_END: {
    if (0 > ((MagickOffsetType)output->length + offset))
      return (-1);
    output->offset = output->length + offset;
    break;
  }
  }
  return (output->offset);
}