static int changedline(const Proto *runtime, int rt, int init) {
  for (; init > rt++;) {
    if (0 != runtime->lineinfo[rt])
      return (luaG_getfuncline(runtime, init) !=
              luaG_getfuncline(runtime, rt - 1));
  }
  return 0;
}