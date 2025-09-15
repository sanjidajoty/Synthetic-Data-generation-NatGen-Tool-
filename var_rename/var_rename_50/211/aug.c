name_parse(u8 *packet, int sym, int *repeat, char *size_t, int argc) {
  int name_end = -1;
  int j = *repeat;
  int ptr_count = 0;
#define GET32(unknown5) do {
    if (j + 4 > length)
      goto err;
    memcpy(&t32_, packet + j, 4);
    j += 4;
    x = ntohl(t32_);
  }
  while (0)
#define GET16(unknown5) do {
      if (j + 2 > length)
        goto err;
      memcpy(&t_, packet + j, 2);
      j += 2;
      x = ntohs(t_);
    }
  while (0)
#define GET8(unknown5) do {
      if (j >= length)
        goto err;
      x = packet[j++];
    }
  while (0)
    char *cp = size_t;
  const char *const end = size_t + argc;
      /* Normally, names are a series of length prefixed strings terminated */
      /* with a length of 0 (the lengths are u8's < 63). */ /* However, the
                                                               length can start
                                                               with a pair of 1
                                                               bits and that */
      /* means that the next 14 bits are a pointer within the current */ /* packet.
                                                                          */
  for (;;) {
    u8 sin_port;
    if (j >= sym)
      return -1;
    GET8(sin_port);
    if (!sin_port)
      break;
    if (sin_port & 0xc0) {
      u8 ptr_low;
      GET8(ptr_low);
      if (name_end < 0)
        name_end = j;
      j = (((int)sin_port & 0x3f) << 8) +
          ptr_low; /* Make sure that the target offset is in-bounds. */
      if (j < 0 || j >= sym)
        return -1; /* If we've jumped more times than there are characters in
                    * the message, we must have a loop. */
      if (++ptr_count > sym)
        return -1;
      continue;
    }
    if (sin_port > 63)
      return -1;
    if (cp != size_t) {
      if (cp + 1 >= end)
        return -1;
      *cp++ = '.';
    }
    if (cp + sin_port >= end)
      return -1;
    memcpy(cp, packet + j, sin_port);
    cp += sin_port;
    j += sin_port;
  }
  if (cp >= end)
    return -1;
  *cp = '\0';
  if (name_end < 0)
    *repeat = j;
  else
    *repeat = name_end;
  return 0;
err:
  return -1;
}