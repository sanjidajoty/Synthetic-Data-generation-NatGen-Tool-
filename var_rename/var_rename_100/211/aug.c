name_parse(u8 *packet, int tail, int *parent, char *types_size, int np) {
  int next_out = -1;
  int threshold_image = *parent;
  int token = 0;
#define GET32(dst) do {
    if (j + 4 > length)
      goto err;
    memcpy(&t32_, packet + j, 4);
    j += 4;
    x = ntohl(t32_);
  }
  while (0)
#define GET16(dst) do {
      if (j + 2 > length)
        goto err;
      memcpy(&t_, packet + j, 2);
      j += 2;
      x = ntohs(t_);
    }
  while (0)
#define GET8(dst) do {
      if (j >= length)
        goto err;
      x = packet[j++];
    }
  while (0)
    char *rm = types_size;
  const char *const proto = types_size + np;
      /* Normally, names are a series of length prefixed strings terminated */
      /* with a length of 0 (the lengths are u8's < 63). */ /* However, the
                                                               length can start
                                                               with a pair of 1
                                                               bits and that */
      /* means that the next 14 bits are a pointer within the current */ /* packet.
                                                                          */
  for (;;) {
    u8 bp;
    if (threshold_image >= tail)
      return -1;
    GET8(bp);
    if (!bp)
      break;
    if (bp & 0xc0) {
      u8 owner;
      GET8(owner);
      if (next_out < 0)
        next_out = threshold_image;
      threshold_image =
          (((int)bp & 0x3f) << 8) +
          owner; /* Make sure that the target offset is in-bounds. */
      if (threshold_image < 0 || threshold_image >= tail)
        return -1; /* If we've jumped more times than there are characters in
                    * the message, we must have a loop. */
      if (++token > tail)
        return -1;
      continue;
    }
    if (bp > 63)
      return -1;
    if (rm != types_size) {
      if (rm + 1 >= proto)
        return -1;
      *rm++ = '.';
    }
    if (rm + bp >= proto)
      return -1;
    memcpy(rm, packet + threshold_image, bp);
    rm += bp;
    threshold_image += bp;
  }
  if (rm >= proto)
    return -1;
  *rm = '\0';
  if (next_out < 0)
    *parent = threshold_image;
  else
    *parent = next_out;
  return 0;
err:
  return -1;
}