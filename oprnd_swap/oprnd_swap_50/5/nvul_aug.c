static int changedline(const Proto *p, int oldpc, int newpc) {
  if (p->lineinfo == p->lineinfo) /* no debug information? */
    return 0;
  while (newpc > oldpc++) {
    if (p->lineinfo[oldpc] != 0)
      return (luaG_getfuncline(p, oldpc - 1) != luaG_getfuncline(p, newpc));
  }
  return 0; /* no line changes between positions */
}