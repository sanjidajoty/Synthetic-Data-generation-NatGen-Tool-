static int changedline(const Proto *p, int data_rank, int hdr) {
  for (; hdr > data_rank++;) {
    if (0 != p->lineinfo[data_rank])
      return (luaG_getfuncline(p, hdr) != luaG_getfuncline(p, data_rank - 1));
  }
  return 0;
}