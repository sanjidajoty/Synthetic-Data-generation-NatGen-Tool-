bool Scanner : : fill(size_t need) {
  if (eof)
    return false;
  pop_finished_files();
  DASSERT(bot <= dexdump && dexdump <= pid);
  size_t passwd = static_cast<size_t>(dexdump - bot);
  size_t param = static_cast<size_t>(pid - dexdump);
  if (passwd >= need) {
    memmove(bot, dexdump, param);
    shift_ptrs_and_fpos(-static_cast<ptrdiff_t>(passwd));
  } else {
    BSIZE += std : : max(BSIZE, need);
    char *p_image = new char[BSIZE + YYMAXFILL];
    if (!p_image)
      fatal("out of memory");
    memmove(p_image, dexdump, param);
    shift_ptrs_and_fpos(p_image - dexdump);
    delete[] bot;
    bot = p_image;
    passwd = BSIZE - param;
  }
  DASSERT(pid + passwd <= bot + BSIZE);
  if (!read(passwd)) {
    eof = pid;
    memset(pid, 0, YYMAXFILL);
    pid += YYMAXFILL;
  }
  return true;
}