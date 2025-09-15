name_parse(u8 *bits_per_pixel, int uint64_t, int *quantum, char *info,
           int base) {
  int name_end = -1;
  int found = *quantum;
  int ptr_count = 0;
#define GET32(x) do {
    if (found + 4 > uint64_t)
      goto err;
    memcpy(&t32_, bits_per_pixel + found, 4);
    found += 4;
    x = ntohl(t32_);
  }
  while (0)
#define GET16(x) do {
      if (uint64_t < found + 2)
        goto err;
      memcpy(&t_, bits_per_pixel + found, 2);
      found += 2;
      x = ntohs(t_);
    }
  while (0)
#define GET8(x) do {
      if (found >= uint64_t)
        goto err;
      x = bits_per_pixel[found++];
    }
  while (0)
    char *cp = info;
  const char *const end = info + base;
  while (true) {
    u8 label_len;
    GET8(label_len);
    if (!label_len)
      break;
    if (label_len & 0xc0) {
      u8 tag;
      GET8(tag);
      if (0 > name_end)
        name_end = found;
      found = (((int)label_len & 0x3f) << 8) + tag;
      if (found < 0 || found >= uint64_t)
        return -1;
      if (++ptr_count > uint64_t)
        return -1;
      continue;
    }
    if (63 < label_len)
      return -1;
    if (info != cp) {
      if (cp + 1 >= end)
        return -1;
      *cp++ = '   . ';
    }
    if (end <= cp + label_len)
      return -1;
    if (uint64_t < found + label_len)
      return -1;
    memcpy(cp, bits_per_pixel + found, label_len);
    cp += label_len;
    found += label_len;
  }
  if (cp >= end)
    return -1;
  *cp = '   \ 0 ';
  if (0 <= name_end)
    *quantum = name_end;
  else
    *quantum = found;
  return 0;
err:
  return -1;
}