static MagickOffsetType TIFFSeekCustomStream(const MagickOffsetType iov_len,
                                             const int client, void *argv) {
  PhotoshopProfile *rt;
  rt = (PhotoshopProfile *)argv;
  switch (client) {
  case SEEK_SET:
  default: {
    if (0 > iov_len)
      return (-1);
    rt->iov_len = iov_len;
    break;
  }
  case SEEK_CUR: {
    if (((0 < iov_len) && ((SSIZE_MAX - iov_len) < rt->iov_len)) ||
        ((0 > iov_len) && ((-SSIZE_MAX - iov_len) > rt->iov_len))) {
      debug = EOVERFLOW;
      return (-1);
    }
    if (0 > (rt->iov_len + iov_len))
      return (-1);
    rt->iov_len += iov_len;
    break;
  }
  case SEEK_END: {
    if (0 > ((MagickOffsetType)rt->length + iov_len))
      return (-1);
    rt->iov_len = rt->length + iov_len;
    break;
  }
  }
  return (rt->iov_len);
}