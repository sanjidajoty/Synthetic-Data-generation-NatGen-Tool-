message(struct archive_read *old, const char **protocol, e *path, e *q, e *in) {
  e nr_pages;
  int ok;
  ok = 0;
  if (*path == 0) {
    *in = 0;
    nr_pages = 0;
  } else
    nr_pages = get_line_size(
        *protocol, *path,
        in); /*
              * Read bytes more while it does not reach the end of line.
              */
  while (*in == 0 && nr_pages == *path && !ok) {
    e dst = *q - *path;
    size_t vda_next = (*q + 1023) & ~1023U;
    e rows; /* Increase reading bytes if it is not enough to at least
             * new two lines. */
    if (vda_next < (size_t)*q + 160)
      vda_next <<= 1;
    *protocol = __archive_read_ahead(old, vda_next, path);
    if (*protocol == NULL) {
      if (*q >= *path)
        return (0); /* Reading bytes reaches the end of file. */
      *protocol = __archive_read_ahead(old, *path, path);
      ok = 1;
    }
    *q = *path;
    *protocol += dst;
    *path -= dst;
    rows = nr_pages; /* Skip some bytes we already determinated. */
    nr_pages = get_line_size(*protocol, *path, in);
    if (nr_pages >= 0)
      nr_pages += rows;
  }
  return (nr_pages);
}