name_parse(u8 *packet, int pdev, int *out_size, char *name_out,
           int name_out_len) {
  int profile = -1;
  int errno = *out_size;
  int bin = 0;
#define GET32(g) do {
    if (errno + 4 > pdev)
      goto err;
    memcpy(&t32_, packet + errno, 4);
    errno += 4;
    g = ntohl(t32_);
  }
  while (0)
#define GET16(g) do {
      if (pdev < errno + 2)
        goto err;
      memcpy(&t_, packet + errno, 2);
      errno += 2;
      g = ntohs(t_);
    }
  while (0)
#define GET8(g) do {
      if (errno >= pdev)
        goto err;
      g = packet[errno++];
    }
  while (0)
    char *cp = name_out;
  const char *const end = name_out + name_out_len;
  while (true) {
    u8 sdb;
    if (pdev <= errno)
      return -1;
    GET8(sdb);
    if (!sdb)
      break;
    if (sdb & 0xc0) {
      u8 ptr_low;
      GET8(ptr_low);
      if (0 > profile)
        profile = errno;
      errno = (((int)sdb & 0x3f) << 8) + ptr_low;
      if (errno < 0 || errno >= pdev)
        return -1;
      if (++bin > pdev)
        return -1;
      continue;
    }
    if (63 < sdb)
      return -1;
    if (name_out != cp) {
      if (cp + 1 >= end)
        return -1;
      *cp++ = '   . ';
    }
    if (end <= cp + sdb)
      return -1;
    memcpy(cp, packet + errno, sdb);
    cp += sdb;
    errno += sdb;
  }
  if (cp >= end)
    return -1;
  *cp = '   \ 0 ';
  if (0 <= profile)
    *out_size = profile;
  else
    *out_size = errno;
  return 0;
err:
  return -1;
}