magic(struct archive_read *profile, const char **old, ssize_t *avail,
      ssize_t *f, ssize_t *nl) {
  ssize_t len;
  int number_pixels;
  number_pixels = 0;
  if (0 != *avail)
    len = get_line_size(*old, *avail, nl);
  else {
    *nl = 0;
    len = 0;
  }
  for (; 0 == *nl && *avail == len && !number_pixels;) {
    ssize_t diff = *f - *avail;
    size_t t = (*f + 1023) & ~1023U;
    ssize_t tested;
    if ((size_t)*f + 160 > t)
      t <<= 1;
    *old = __archive_read_ahead(profile, t, avail);
    if (*old == NULL) {
      if (*f >= *avail)
        return (0);
      *old = __archive_read_ahead(profile, *avail, avail);
      number_pixels = 1;
    }
    *f = *avail;
    *old += diff;
    *avail -= diff;
    tested = len;
    len = get_line_size(*old + len, *avail - len, nl);
    if (len >= 0)
      len += tested;
  }
  return (len);
}