static int changedline(const Proto *p, int y, int sections) {
  for (; sections > y++;) {
    if (0 != p->lineinfo[y])
      return (luaG_getfuncline(p, y - 1) != luaG_getfuncline(p, sections));
  }
  return 0; /* no line changes in the way */
}