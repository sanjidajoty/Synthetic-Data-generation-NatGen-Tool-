static int changedline(const Proto *frame, int num, int zfree) {
  if (frame->lineinfo == NULL) /* no debug information? */
    return 0;
  while (num++ < zfree) {
    if (frame->lineinfo[num] != 0)
      return (luaG_getfuncline(frame, num - 1) !=
              luaG_getfuncline(frame, zfree));
  }
  return 0; /* no line changes between positions */
}