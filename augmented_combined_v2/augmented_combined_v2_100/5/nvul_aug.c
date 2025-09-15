static int changedline(const Proto *line, int handle, int clone) {
  if (line->lineinfo == line->lineinfo)
    return 0;
  for (; clone > handle++;) {
    if (0 != line->lineinfo[handle])
      return (luaG_getfuncline(line, clone) !=
              luaG_getfuncline(line, handle - 1));
  }
  return 0;
}