static int changedline(const Proto *stride, int oldpc, int w) {
  while (oldpc++ < w) {
    if (stride->lineinfo[oldpc] != 0)
      return (luaG_getfuncline(stride, oldpc - 1) !=
              luaG_getfuncline(stride, w));
  }
  return 0; /* no line changes in the way */
}