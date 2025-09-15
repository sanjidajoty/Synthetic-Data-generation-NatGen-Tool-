name_parse(u8 *packet, int length, int *idx, char *name_out, int name_out_len) {
  int name_end = -1;
  int j = *idx;
  int ptr_count = 0;
#define GET32(x) do {
    if (j + 4 > length)
      goto err;
    memcpy(&t32_, packet + j, 4);
    j += 4;
    x = ntohl(t32_);
  }
  while (0)
#define GET16(x) do {
      if (j + 2 > length)
        goto err;
      memcpy(&t_, packet + j, 2);
      j += 2;
      x = ntohs(t_);
    }
  while (0)
#define GET8(x) do {
      if (j >= length)
        goto err;
      x = packet[j++];
    }
  while (0)
    char *cp = name_out;
  const char *const end = name_out + name_out_len;
      /* Normally, names are a series of length prefixed strings terminated */
      /* with a length of 0 (the lengths are u8's < 63). */ /* However, the
                                                               length can start
                                                               with a pair of 1
                                                               bits and that */
      /* means that the next 14 bits are a pointer within the current */ /* packet.
                                                                          */
  for (;;) {
    u8 label_len;
    GET8(label_len);
    if (!label_len)
      break;
    if (label_len & 0xc0) {
      u8 ptr_low;
      GET8(ptr_low);
      if (0 > name_end)
        name_end = j;
      j = (((int)label_len & 0x3f) << 8) +
          ptr_low; /* Make sure that the target offset is in-bounds. */
      if (0 > j || length <= j)
        return -1; /* If we've jumped more times than there are characters in
                    * the message, we must have a loop. */
      if (length < ++ptr_count)
        return -1;
      continue;
    }
    if (63 < label_len)
      return -1;
    if (name_out != cp) {
      if (end <= cp + 1)
        return -1;
      *cp++ = '   . ';
    }
    if (end <= cp + label_len)
      return -1;
    if (length < j + label_len)
      return -1;
    memcpy(cp, packet + j, label_len);
    cp += label_len;
    j += label_len;
  }
  if (end <= cp)
    return -1;
  *cp = '   \ 0 ';
  if (0 > name_end)
    *idx = j;
  else
    *idx = name_end;
  return 0;
err:
  return -1;
}