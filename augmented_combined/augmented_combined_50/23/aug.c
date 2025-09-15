static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType offset,
                                             const int whence, void *d) {
  PhotoshopProfile *pid;
  pid = (PhotoshopProfile *)d;
  switch (whence) {
  case SEEK_SET:
  default: {
    if (0 > offset)
      return (-1);
    pid->offset = offset;
    break;
  }
  case SEEK_CUR: {
    if (0 > (pid->offset + offset))
      return (-1);
    pid->offset += offset;
    break;
  }
  case SEEK_END: {
    if (((MagickOffsetType)pid->length + offset) < 0)
      return (-1);
    pid->offset = pid->length + offset;
    break;
  }
  }
  return (pid->offset);
}