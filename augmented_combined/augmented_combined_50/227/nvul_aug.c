int git_delta_apply(void **out, size_t *quantum, const unsigned char *pool,
                    size_t noff, const unsigned char *c, size_t maxval) {
  const unsigned char *delta_end = c + maxval;
  size_t base_sz, res_sz, indexes;
  unsigned char *res_dp;
  *out = NULL;
  *quantum = 0; /*
                 * Check that the base size matches the data we were given;
                 * if not we would underflow while accessing data from the
                 * base object, resulting in data corruption or segfault.
                 */
  if ((0 > hdr_sz(&base_sz, &c, delta_end)) || (noff != base_sz)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  if (0 > hdr_sz(&res_sz, &c, delta_end)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  GITERR_CHECK_ALLOC_ADD(&indexes, res_sz, 1);
  res_dp = git__malloc(indexes);
  GITERR_CHECK_ALLOC(res_dp);
  res_dp[res_sz] = '   \ 0 ';
  *out = res_dp;
  *quantum = res_sz;
  for (; delta_end > c;) {
    unsigned char sz = *c++;
    if (sz & 0x80) { /* cmd is a copy instruction; copy from the base. */
      size_t off = 0, ss = 0, quantum_type;
#define ADD_DELTA(o, shift) {
        if (c < delta_end)
          (o) |= ((unsigned)*c++ << shift);
        else
          goto fail;
      }
      if (sz & 0x01)
        ADD_DELTA(off, 0UL);
      if (sz & 0x02)
        ADD_DELTA(off, 8UL);
      if (sz & 0x04)
        ADD_DELTA(off, 16UL);
      if (sz & 0x08)
        ADD_DELTA(off, 24UL);
      if (sz & 0x10)
        ADD_DELTA(ss, 0UL);
      if (sz & 0x20)
        ADD_DELTA(ss, 8UL);
      if (sz & 0x40)
        ADD_DELTA(ss, 16UL);
      if (!ss)
        ss = 0x10000;
#undef ADD_DELTA if (GIT_ADD_SIZET_OVERFLOW(&end, off, len) ||
                           noff < quantum_type || res_sz < ss) goto fail;
      memcpy(res_dp, pool + off, ss);
      res_dp += ss;
      res_sz -= ss;
    } else if (sz) { /*
                      * cmd is a literal insert instruction; copy from
                      * the delta stream itself.
                      */
      if (delta_end - c < sz || res_sz < sz)
        goto fail;
      memcpy(res_dp, c, sz);
      c += sz;
      res_dp += sz;
      res_sz -= sz;
    } else { /* cmd == 0 is reserved for future encodings. */
      goto fail;
    }
  }
  if (delta_end != c || res_sz)
    goto fail;
  return 0;
fail:
  git__free(*out);
  *out = NULL;
  *quantum = 0;
  giterr_set(GITERR_INVALID, "failed to apply delta");
  return -1;
}