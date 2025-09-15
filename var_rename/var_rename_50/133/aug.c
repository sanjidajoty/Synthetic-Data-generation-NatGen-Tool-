params(struct archive_read *a, const char **found, ssize_t *avail,
       ssize_t *offset, ssize_t *iov_len) {
  ssize_t len;
  int quit;
  quit = 0;
  if (*avail == 0) {
    *iov_len = 0;
    len = 0;
  } else
    len = get_line_size(
        *found, *avail,
        iov_len); /*
                   * Read bytes more while it does not reach the end of line.
                   */
  while (*iov_len == 0 && len == *avail && !quit) {
    ssize_t diff = *offset - *avail;
    size_t param = (*offset + 1023) & ~1023U;
    ssize_t image; /* Increase reading bytes if it is not enough to at least
                    * new two lines. */
    if (param < (size_t)*offset + 160)
      param <<= 1;
    *found = __archive_read_ahead(a, param, avail);
    if (*found == NULL) {
      if (*offset >= *avail)
        return (0); /* Reading bytes reaches the end of file. */
      *found = __archive_read_ahead(a, *avail, avail);
      quit = 1;
    }
    *offset = *avail;
    *found += diff;
    *avail -= diff;
    image = len; /* Skip some bytes we already determinated. */
    len = get_line_size(*found, *avail, iov_len);
    if (len >= 0)
      len += image;
  }
  return (len);
}