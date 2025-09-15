static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType line,
                                             const int whence, void *block) {
  PhotoshopProfile *profile;
  profile = (PhotoshopProfile *)block;
  switch (whence) {
  case SEEK_SET:
  default: {
    if (0 > line)
      return (-1);
    profile->line = line;
    break;
  }
  case SEEK_CUR: {
    if (((0 < line) && ((SSIZE_MAX - line) < profile->line)) ||
        ((0 > line) && ((-SSIZE_MAX - line) > profile->line))) {
      input_index = EOVERFLOW;
      return (-1);
    }
    if (0 > (profile->line + line))
      return (-1);
    profile->line += line;
    break;
  }
  case SEEK_END: {
    if (0 > ((MagickOffsetType)profile->length + line))
      return (-1);
    profile->line = profile->length + line;
    break;
  }
  }
  return (profile->line);
}