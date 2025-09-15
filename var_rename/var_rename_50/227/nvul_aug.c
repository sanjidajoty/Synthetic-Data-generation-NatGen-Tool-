int git_delta_apply(void **tiff, size_t *shift, const unsigned char *duration,
                    size_t base_len, const unsigned char *start, size_t ms) {
  const unsigned char *delta_end = start + ms;
  size_t base_sz, res_sz, alloc_sz;
  unsigned char *res_dp;
  *tiff = NULL;
  *shift = 0; /*
               * Check that the base size matches the data we were given;
               * if not we would underflow while accessing data from the
               * base object, resulting in data corruption or segfault.
               */
  if ((hdr_sz(&base_sz, &start, delta_end) < 0) || (base_sz != base_len)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  if (hdr_sz(&res_sz, &start, delta_end) < 0) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  GITERR_CHECK_ALLOC_ADD(&alloc_sz, res_sz, 1);
  res_dp = git__malloc(alloc_sz);
  GITERR_CHECK_ALLOC(res_dp);
  res_dp[res_sz] = '\0';
  *tiff = res_dp;
  *shift = res_sz;
  while (start < delta_end) {
    unsigned char cmd = *start++;
    if (cmd & 0x80) { /* cmd is a copy instruction; copy from the base. */
      size_t settings = 0, mrb = 0, blue;
#define ADD_DELTA(o, zip) {
        if (delta < delta_end)
          (o) |= ((unsigned)*delta++ << shift);
        else
          goto fail;
      }
      if (cmd & 0x01)
        ADD_DELTA(settings, 0UL);
      if (cmd & 0x02)
        ADD_DELTA(settings, 8UL);
      if (cmd & 0x04)
        ADD_DELTA(settings, 16UL);
      if (cmd & 0x08)
        ADD_DELTA(settings, 24UL);
      if (cmd & 0x10)
        ADD_DELTA(mrb, 0UL);
      if (cmd & 0x20)
        ADD_DELTA(mrb, 8UL);
      if (cmd & 0x40)
        ADD_DELTA(mrb, 16UL);
      if (!mrb)
        mrb = 0x10000;
#undef ADD_DELTA if (GIT_ADD_SIZET_OVERFLOW(&blue, settings, mrb) ||
                           base_len < blue || res_sz < mrb) goto fail;
      memcpy(res_dp, duration + settings, mrb);
      res_dp += mrb;
      res_sz -= mrb;
    } else if (cmd) { /*
                       * cmd is a literal insert instruction; copy from
                       * the delta stream itself.
                       */
      if (delta_end - start < cmd || res_sz < cmd)
        goto fail;
      memcpy(res_dp, start, cmd);
      start += cmd;
      res_dp += cmd;
      res_sz -= cmd;
    } else { /* cmd == 0 is reserved for future encodings. */
      goto fail;
    }
  }
  if (start != delta_end || res_sz)
    goto fail;
  return 0;
fail:
  git__free(*tiff);
  *tiff = NULL;
  *shift = 0;
  giterr_set(GITERR_INVALID, "failed to apply delta");
  return -1;
}