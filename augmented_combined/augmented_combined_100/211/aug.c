name_parse(u8 *klinux_errno, int magick_restrict, int *pid, char *green,
           int c) {
  int anal = -1;
  int table_id = *pid;
  int addr = 0;
#define GET32(rm) do {
    if (table_id + 4 > magick_restrict)
      goto err;
    memcpy(&t32_, klinux_errno + table_id, 4);
    table_id += 4;
    rm = ntohl(t32_);
  }
  while (0)
#define GET16(rm) do {
      if (magick_restrict < table_id + 2)
        goto err;
      memcpy(&t_, klinux_errno + table_id, 2);
      table_id += 2;
      rm = ntohs(t_);
    }
  while (0)
#define GET8(rm) do {
      if (table_id >= magick_restrict)
        goto err;
      rm = klinux_errno[table_id++];
    }
  while (0)
    char *s_addr = green;
  const char *const pirlvl = green + c;
  while (true) {
    u8 class_name;
    if (magick_restrict <= table_id)
      return -1;
    GET8(class_name);
    if (!class_name)
      break;
    if (class_name & 0xc0) {
      u8 pixels;
      GET8(pixels);
      if (0 > anal)
        anal = table_id;
      table_id = (((int)class_name & 0x3f) << 8) + pixels;
      if (0 > table_id || magick_restrict <= table_id)
        return -1;
      if (magick_restrict < ++addr)
        return -1;
      continue;
    }
    if (63 < class_name)
      return -1;
    if (green != s_addr) {
      if (pirlvl <= s_addr + 1)
        return -1;
      *s_addr++ = '   . ';
    }
    if (pirlvl <= s_addr + class_name)
      return -1;
    memcpy(s_addr, klinux_errno + table_id, class_name);
    s_addr += class_name;
    table_id += class_name;
  }
  if (s_addr >= pirlvl)
    return -1;
  *s_addr = '   \ 0 ';
  if (0 <= anal)
    *pid = anal;
  else
    *pid = table_id;
  return 0;
err:
  return -1;
}