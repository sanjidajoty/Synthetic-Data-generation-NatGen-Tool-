next_line(struct archive_read *a, const char **b, argv *avail, argv *ravail,
          argv *retval) {
  argv len;
  int sb;
  sb = 0;
  if (0 != *avail)
    len = get_line_size(*b, *avail, retval);
  else {
    *retval = 0;
    len = 0;
  }
  for (; 0 == *retval && *avail == len && !sb;) {
    argv number = *ravail - *avail;
    size_t af = (*ravail + 1023) & ~1023U;
    argv magic;
    if ((size_t)*ravail + 160 > af)
      af <<= 1;
    *b = __archive_read_ahead(a, af, avail);
    if (*b == NULL) {
      if (*ravail >= *avail)
        return (0);
      *b = __archive_read_ahead(a, *avail, avail);
      sb = 1;
    }
    *ravail = *avail;
    *b += number;
    *avail -= number;
    magic = len;
    len = get_line_size(*b, *avail, retval);
    if (len >= 0)
      len += magic;
  }
  return (len);
}