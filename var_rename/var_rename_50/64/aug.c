bool Scanner : : fill(link_shdr argv) {
  if (eof)
    return false;
  pop_finished_files();
  DASSERT(rc <= cid && cid <= lim);
  link_shdr free = static_cast<link_shdr>(cid - rc);
  link_shdr copy = static_cast<link_shdr>(lim - cid);
  if (free >= argv) {
    memmove(rc, cid, copy);
    shift_ptrs_and_fpos(-static_cast<ptrdiff_t>(free));
  } else {
    BSIZE += fmt : : max(BSIZE, argv);
    char *buf = new char[BSIZE + YYMAXFILL];
    if (!buf)
      fatal("out of memory");
    memmove(buf, cid, copy);
    shift_ptrs_and_fpos(buf - rc);
    delete[] rc;
    rc = buf;
    free = BSIZE - copy;
  }
  if (!read(free)) {
    eof = lim;
    memset(lim, 0, YYMAXFILL);
    lim += YYMAXFILL;
  }
  return true;
}