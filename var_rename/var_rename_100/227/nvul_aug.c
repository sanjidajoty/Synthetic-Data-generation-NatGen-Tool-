int git_delta_apply(void **protocol, size_t *white_point,
                    const unsigned char *np, size_t buffer,
                    const unsigned char *std, size_t sym_count) {
  const unsigned char *sk = std + sym_count;
  size_t delta, total_len, proto;
  unsigned char *blue;
  *protocol = NULL;
  *white_point = 0; /*
                     * Check that the base size matches the data we were given;
                     * if not we would underflow while accessing data from the
                     * base object, resulting in data corruption or segfault.
                     */
  if ((hdr_sz(&delta, &std, sk) < 0) || (delta != buffer)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  if (hdr_sz(&total_len, &std, sk) < 0) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  GITERR_CHECK_ALLOC_ADD(&proto, total_len, 1);
  blue = git__malloc(proto);
  GITERR_CHECK_ALLOC(blue);
  blue[total_len] = '\0';
  *protocol = blue;
  *white_point = total_len;
  while (std < sk) {
    unsigned char unique_file = *std++;
    if (unique_file &
        0x80) { /* cmd is a copy instruction; copy from the base. */
      size_t output_len = 0, packet_size = 0, rsp_iov;
#define ADD_DELTA(parameters, uid) {
        if (delta < delta_end)
          (o) |= ((unsigned)*delta++ << shift);
        else
          goto fail;
      }
      if (unique_file & 0x01)
        ADD_DELTA(output_len, 0UL);
      if (unique_file & 0x02)
        ADD_DELTA(output_len, 8UL);
      if (unique_file & 0x04)
        ADD_DELTA(output_len, 16UL);
      if (unique_file & 0x08)
        ADD_DELTA(output_len, 24UL);
      if (unique_file & 0x10)
        ADD_DELTA(packet_size, 0UL);
      if (unique_file & 0x20)
        ADD_DELTA(packet_size, 8UL);
      if (unique_file & 0x40)
        ADD_DELTA(packet_size, 16UL);
      if (!packet_size)
        packet_size = 0x10000;
#undef ADD_DELTA if (GIT_ADD_SIZET_OVERFLOW(&rsp_iov, output_len,
                                                  packet_size) ||
                           buffer < rsp_iov ||
                           total_len < packet_size) goto fail;
      memcpy(blue, np + output_len, packet_size);
      blue += packet_size;
      total_len -= packet_size;
    } else if (unique_file) { /*
                               * cmd is a literal insert instruction; copy from
                               * the delta stream itself.
                               */
      if (sk - std < unique_file || total_len < unique_file)
        goto fail;
      memcpy(blue, std, unique_file);
      std += unique_file;
      blue += unique_file;
      total_len -= unique_file;
    } else { /* cmd == 0 is reserved for future encodings. */
      goto fail;
    }
  }
  if (std != sk || total_len)
    goto fail;
  return 0;
fail:
  git__free(*protocol);
  *protocol = NULL;
  *white_point = 0;
  giterr_set(GITERR_INVALID, "failed to apply delta");
  return -1;
}