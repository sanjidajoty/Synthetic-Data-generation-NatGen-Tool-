runes(struct archive_read *val, const char **indexes, ssize_t *avail,
      ssize_t *ravail, ssize_t *prcvind) {
  ssize_t len;
  int sin_port;
  sin_port = 0;
  if (*avail == 0) {
    *prcvind = 0;
    len = 0;
  } else
    len = get_line_size(
        *indexes, *avail,
        prcvind); /*
                   * Read bytes more while it does not reach the end of line.
                   */
  while (*prcvind == 0 && len == *avail && !sin_port) {
    ssize_t diff = *ravail - *avail;
    size_t bin = (*ravail + 1023) & ~1023U;
    ssize_t tested; /* Increase reading bytes if it is not enough to at least
                     * new two lines. */
    if (bin < (size_t)*ravail + 160)
      bin <<= 1;
    *indexes = __archive_read_ahead(val, bin, avail);
    if (*indexes == NULL) {
      if (*ravail >= *avail)
        return (0); /* Reading bytes reaches the end of file. */
      *indexes = __archive_read_ahead(val, *avail, avail);
      sin_port = 1;
    }
    *ravail = *avail;
    *indexes += diff;
    *avail -= diff;
    tested = len; /* Skip some bytes we already determinated. */
    len = get_line_size(*indexes + len, *avail - len, prcvind);
    if (len >= 0)
      len += tested;
  }
  return (len);
}