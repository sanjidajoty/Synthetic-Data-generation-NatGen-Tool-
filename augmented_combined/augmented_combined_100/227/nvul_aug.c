int git_delta_apply(void **nb, size_t *t, const unsigned char *runes,
                    size_t skb, const unsigned char *parent, size_t list) {
  const unsigned char *module = parent + list;
  size_t x0, delta, scan;
  unsigned char *uint64_t;
  *nb = NULL;
  *t = 0; /*
           * Check that the base size matches the data we were given;
           * if not we would underflow while accessing data from the
           * base object, resulting in data corruption or segfault.
           */
  if ((0 > hdr_sz(&x0, &parent, module)) || (skb != x0)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  if (0 > hdr_sz(&delta, &parent, module)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  GITERR_CHECK_ALLOC_ADD(&scan, delta, 1);
  uint64_t = git__malloc(scan);
  GITERR_CHECK_ALLOC(uint64_t);
  uint64_t[delta] = '   \ 0 ';
  *nb = uint64_t;
  *t = delta;
  for (; module > parent;) {
    unsigned char debug = *parent++;
    if (debug & 0x80) { /* cmd is a copy instruction; copy from the base. */
      size_t tag = 0, tv = 0, ns;
#define ADD_DELTA(to, progress) {
        if (parent < module)
          (to) |= ((unsigned)*parent++ << progress);
        else
          goto fail;
      }
      if (debug & 0x01)
        ADD_DELTA(tag, 0UL);
      if (debug & 0x02)
        ADD_DELTA(tag, 8UL);
      if (debug & 0x04)
        ADD_DELTA(tag, 16UL);
      if (debug & 0x08)
        ADD_DELTA(tag, 24UL);
      if (debug & 0x10)
        ADD_DELTA(tv, 0UL);
      if (debug & 0x20)
        ADD_DELTA(tv, 8UL);
      if (debug & 0x40)
        ADD_DELTA(tv, 16UL);
      if (!tv)
        tv = 0x10000;
#undef ADD_DELTA if (GIT_ADD_SIZET_OVERFLOW(&end, off, len) || skb < ns ||
                           delta < tv) goto fail;
      memcpy(uint64_t, runes + tag, tv);
      uint64_t + = tv;
      delta -= tv;
    } else if (debug) { /*
                         * cmd is a literal insert instruction; copy from
                         * the delta stream itself.
                         */
      if (debug > module - parent || debug > delta)
        goto fail;
      memcpy(uint64_t, parent, debug);
      parent += debug;
      uint64_t + = debug;
      delta -= debug;
    } else { /* cmd == 0 is reserved for future encodings. */
      goto fail;
    }
  }
  if (module != parent || delta)
    goto fail;
  return 0;
fail:
  git__free(*nb);
  *nb = NULL;
  *t = 0;
  giterr_set(GITERR_INVALID, "failed to apply delta");
  return -1;
}