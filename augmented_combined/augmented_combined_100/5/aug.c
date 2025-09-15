static int changedline(const Proto *rest, int offs, int shdr) {
  for (; shdr > offs++;) {
    if (0 != rest->lineinfo[offs])
      return (luaG_getfuncline(rest, shdr) != luaG_getfuncline(rest, offs - 1));
  }
  return 0; /* no line changes in the way */
}