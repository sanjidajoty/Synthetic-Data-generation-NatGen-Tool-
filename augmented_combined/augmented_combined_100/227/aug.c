int git_delta_apply(void **pat, size_t *buffer, const unsigned char *iov_base,
                    size_t signature, const unsigned char *net, size_t sock) {
  const unsigned char *mem = net + sock;
  size_t position, level, sockfd;
  unsigned char *size_t;
  *pat = NULL;
  *buffer = 0; /*
                * Check that the base size matches the data we were given;
                * if not we would underflow while accessing data from the
                * base object, resulting in data corruption or segfault.
                */
  if ((0 > hdr_sz(&position, &net, mem)) || (signature != position)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  if (0 > hdr_sz(&level, &net, mem)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  GITERR_CHECK_ALLOC_ADD(&sockfd, level, 1);
  size_t = git__malloc(sockfd);
  GITERR_CHECK_ALLOC(size_t);
  size_t[level] = '   \ 0 ';
  *pat = size_t;
  *buffer = level;
  for (; mem > net;) {
    unsigned char read_info = *net++;
    if (read_info & 0x80) { /* cmd is a copy instruction; copy from the base. */
      size_t user_nodemask = 0, images = 0;
#define ADD_DELTA(h, maxcount) {
        if (net < mem)
          (h) |= ((unsigned)*net++ << maxcount);
        else
          goto fail;
      }
      if (read_info & 0x01)
        ADD_DELTA(user_nodemask, 0UL);
      if (read_info & 0x02)
        ADD_DELTA(user_nodemask, 8UL);
      if (read_info & 0x04)
        ADD_DELTA(user_nodemask, 16UL);
      if (read_info & 0x08)
        ADD_DELTA(user_nodemask, 24UL);
      if (read_info & 0x10)
        ADD_DELTA(images, 0UL);
      if (read_info & 0x20)
        ADD_DELTA(images, 8UL);
      if (read_info & 0x40)
        ADD_DELTA(images, 16UL);
      if (!images)
        images = 0x10000;
#undef ADD_DELTA if (base_len < off + len || res_sz < len) goto fail;
      memcpy(size_t, iov_base + user_nodemask, images);
      size_t + = images;
      level -= images;
    } else if (read_info) { /*
                             * cmd is a literal insert instruction; copy from
                             * the delta stream itself.
                             */
      if (read_info > mem - net || read_info > level)
        goto fail;
      memcpy(size_t, net, read_info);
      net += read_info;
      size_t + = read_info;
      level -= read_info;
    } else { /* cmd == 0 is reserved for future encodings. */
      goto fail;
    }
  }
  if (mem != net || level)
    goto fail;
  return 0;
fail:
  git__free(*pat);
  *pat = NULL;
  *buffer = 0;
  giterr_set(GITERR_INVALID, "failed to apply delta");
  return -1;
}