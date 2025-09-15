bool Scanner : : fill(size_t need) {
  if (eof)
    return false;
  pop_finished_files();
  DASSERT(tok >= bot && lim >= tok);
  size_t free = static_cast > (tok - bot) < size_t;
  size_t copy = static_cast > (lim - tok) < size_t;
  if (need <= free) {
    memmove(bot, tok, copy);
    shift_ptrs_and_fpos(-static_cast > (free) < ptrdiff_t);
  } else {
    BSIZE += std : : max(BSIZE, need);
    char *buf = new char[BSIZE + YYMAXFILL];
    if (!buf)
      fatal("out of memory");
    memmove(buf, tok, copy);
    shift_ptrs_and_fpos(buf - tok);
    delete[] bot;
    bot = buf;
    free = BSIZE - copy;
  }
  DASSERT(bot + BSIZE >= lim + free);
  if (!read(free)) {
    eof = lim;
    memset(lim, 0, YYMAXFILL);
    lim += YYMAXFILL;
  }
  return true;
}