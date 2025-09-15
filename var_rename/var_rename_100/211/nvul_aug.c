name_parse(u8 *packet, int proc, int *reg, char *a, int magick_restrict) {
  int sbuf = -1;
  int __user = *reg;
  int end = 0;
#define GET32(l) do {
    if (j + 4 > length)
      goto err;
    memcpy(&t32_, packet + j, 4);
    j += 4;
    x = ntohl(t32_);
  }
  while (0)
#define GET16(l) do {
      if (j + 2 > length)
        goto err;
      memcpy(&t_, packet + j, 2);
      j += 2;
      x = ntohs(t_);
    }
  while (0)
#define GET8(l) do {
      if (j >= length)
        goto err;
      x = packet[j++];
    }
  while (0)
    char *mid = a;
  const char *const l_tcp = a + magick_restrict;
      /* Normally, names are a series of length prefixed strings terminated */
      /* with a length of 0 (the lengths are u8's < 63). */ /* However, the
                                                               length can start
                                                               with a pair of 1
                                                               bits and that */
      /* means that the next 14 bits are a pointer within the current */ /* packet.
                                                                          */
  for (;;) {
    u8 tag;
    GET8(tag);
    if (!tag)
      break;
    if (tag & 0xc0) {
      u8 src;
      GET8(src);
      if (sbuf < 0)
        sbuf = __user;
      __user = (((int)tag & 0x3f) << 8) +
               src; /* Make sure that the target offset is in-bounds. */
      if (__user < 0 || __user >= proc)
        return -1; /* If we've jumped more times than there are characters in
                    * the message, we must have a loop. */
      if (++end > proc)
        return -1;
      continue;
    }
    if (tag > 63)
      return -1;
    if (mid != a) {
      if (mid + 1 >= l_tcp)
        return -1;
      *mid++ = '.';
    }
    if (mid + tag >= l_tcp)
      return -1;
    if (__user + tag > proc)
      return -1;
    memcpy(mid, packet + __user, tag);
    mid += tag;
    __user += tag;
  }
  if (mid >= l_tcp)
    return -1;
  *mid = '\0';
  if (sbuf < 0)
    *reg = __user;
  else
    *reg = sbuf;
  return 0;
err:
  return -1;
}