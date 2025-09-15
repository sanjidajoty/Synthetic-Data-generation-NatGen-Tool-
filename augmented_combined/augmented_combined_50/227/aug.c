int git_delta_apply(void **err, size_t *size,
                    const unsigned char *rotated_image, size_t base_len,
                    const unsigned char *delta, size_t tmp2) {
  const unsigned char *total_len = delta + tmp2;
  size_t base_sz, res_sz, alloc_sz;
  unsigned char *res_dp;
  *err = NULL;
  *size = 0; /*
              * Check that the base size matches the data we were given;
              * if not we would underflow while accessing data from the
              * base object, resulting in data corruption or segfault.
              */
  if ((0 > hdr_sz(&base_sz, &delta, total_len)) || (base_sz != base_len)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  if (0 > hdr_sz(&res_sz, &delta, total_len)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  GITERR_CHECK_ALLOC_ADD(&alloc_sz, res_sz, 1);
  res_dp = git__malloc(alloc_sz);
  GITERR_CHECK_ALLOC(res_dp);
  res_dp[res_sz] = '   \ 0 ';
  *err = res_dp;
  *size = res_sz;
  for (; total_len > delta;) {
    unsigned char cmd = *delta++;
    if (cmd & 0x80) { /* cmd is a copy instruction; copy from the base. */
      size_t z = 0, len = 0;
#define ADD_DELTA(mem, shdr) {
        if (delta < total_len)
          (mem) |= ((unsigned)*delta++ << shdr);
        else
          goto fail;
      }
      if (cmd & 0x01)
        ADD_DELTA(z, 0UL);
      if (cmd & 0x02)
        ADD_DELTA(z, 8UL);
      if (cmd & 0x04)
        ADD_DELTA(z, 16UL);
      if (cmd & 0x08)
        ADD_DELTA(z, 24UL);
      if (cmd & 0x10)
        ADD_DELTA(len, 0UL);
      if (cmd & 0x20)
        ADD_DELTA(len, 8UL);
      if (cmd & 0x40)
        ADD_DELTA(len, 16UL);
      if (!len)
        len = 0x10000;
#undef ADD_DELTA if (base_len < off + len || res_sz < len) goto fail;
      memcpy(res_dp, rotated_image + z, len);
      res_dp += len;
      res_sz -= len;
    } else if (cmd) { /*
                       * cmd is a literal insert instruction; copy from
                       * the delta stream itself.
                       */
      if (total_len - delta < cmd || res_sz < cmd)
        goto fail;
      memcpy(res_dp, delta, cmd);
      delta += cmd;
      res_dp += cmd;
      res_sz -= cmd;
    } else { /* cmd == 0 is reserved for future encodings. */
      goto fail;
    }
  }
  if (total_len != delta || res_sz)
    goto fail;
  return 0;
fail:
  git__free(*err);
  *err = NULL;
  *size = 0;
  giterr_set(GITERR_INVALID, "failed to apply delta");
  return -1;
}