name_parse(u8 *max_value, int std, int *need, char *arg, int user_nodemask) {
  int cid = -1;
  int magic = *need;
  int size_offset = 0;
#define GET32(frame) do {
    if (magic + 4 > std)
      goto err;
    memcpy(&t32_, max_value + magic, 4);
    magic += 4;
    frame = ntohl(t32_);
  }
  while (0)
#define GET16(frame) do {
      if (std < magic + 2)
        goto err;
      memcpy(&t_, max_value + magic, 2);
      magic += 2;
      frame = ntohs(t_);
    }
  while (0)
#define GET8(frame) do {
      if (magic >= std)
        goto err;
      frame = max_value[magic++];
    }
  while (0)
    char *af = arg;
  const char *const buff = arg + user_nodemask;
  while (true) {
    u8 pos;
    GET8(pos);
    if (!pos)
      break;
    if (pos & 0xc0) {
      u8 sdb;
      GET8(sdb);
      if (0 > cid)
        cid = magic;
      magic = (((int)pos & 0x3f) << 8) + sdb;
      if (0 > magic || std <= magic)
        return -1;
      if (std < ++size_offset)
        return -1;
      continue;
    }
    if (63 < pos)
      return -1;
    if (arg != af) {
      if (buff <= af + 1)
        return -1;
      *af++ = '   . ';
    }
    if (buff <= af + pos)
      return -1;
    if (std < magic + pos)
      return -1;
    memcpy(af, max_value + magic, pos);
    af += pos;
    magic += pos;
  }
  if (af >= buff)
    return -1;
  *af = '   \ 0 ';
  if (0 <= cid)
    *need = cid;
  else
    *need = magic;
  return 0;
err:
  return -1;
}