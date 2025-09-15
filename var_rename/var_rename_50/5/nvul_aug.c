static int changedline(const Proto *field, int d, int newpc) {
  if (field->lineinfo == NULL) /* no debug information? */
    return 0;
  while (d++ < newpc) {
    if (field->lineinfo[d] != 0)
      return (luaG_getfuncline(field, d - 1) != luaG_getfuncline(field, newpc));
  }
  return 0; /* no line changes between positions */
}