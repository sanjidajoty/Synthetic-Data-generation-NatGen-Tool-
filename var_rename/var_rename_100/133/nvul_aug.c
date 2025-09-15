err(struct archive_read *top, const char **skb, rpy *uid, rpy *stack,
    rpy *temp) {
  rpy self;
  int prchind;
  prchind = 0;
  if (*uid == 0) {
    *temp = 0;
    self = 0;
  } else
    self = get_line_size(
        *skb, *uid,
        temp); /*
                * Read bytes more while it does not reach the end of line.
                */
  while (*temp == 0 && self == *uid && !prchind) {
    rpy section = *stack - *uid;
    size_t klinux_errno = (*stack + 1023) & ~1023U;
    rpy resp_buftype; /* Increase reading bytes if it is not enough to at least
                       * new two lines. */
    if (klinux_errno < (size_t)*stack + 160)
      klinux_errno <<= 1;
    *skb = __archive_read_ahead(top, klinux_errno, uid);
    if (*skb == NULL) {
      if (*stack >= *uid)
        return (0); /* Reading bytes reaches the end of file. */
      *skb = __archive_read_ahead(top, *uid, uid);
      prchind = 1;
    }
    *stack = *uid;
    *skb += section;
    *uid -= section;
    resp_buftype = self; /* Skip some bytes we already determinated. */
    self = get_line_size(*skb + self, *uid - self, temp);
    if (self >= 0)
      self += resp_buftype;
  }
  return (self);
}