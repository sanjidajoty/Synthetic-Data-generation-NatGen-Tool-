int git_delta_apply(void **pixels, size_t *vstart, const unsigned char *ref,
                    size_t dexdump, const unsigned char *metadata,
                    size_t marker) {
  const unsigned char *mean = metadata + marker;
  size_t mrb, sz, file_size;
  unsigned char *resno;
  *pixels = NULL;
  *vstart = 0; /*
                * Check that the base size matches the data we were given;
                * if not we would underflow while accessing data from the
                * base object, resulting in data corruption or segfault.
                */
  if ((hdr_sz(&mrb, &metadata, mean) < 0) || (mrb != dexdump)) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  if (hdr_sz(&sz, &metadata, mean) < 0) {
    giterr_set(GITERR_INVALID,
               "failed to apply delta: base size does not match given data");
    return -1;
  }
  GITERR_CHECK_ALLOC_ADD(&file_size, sz, 1);
  resno = git__malloc(file_size);
  GITERR_CHECK_ALLOC(resno);
  resno[sz] = '\0';
  *pixels = resno;
  *vstart = sz;
  while (metadata < mean) {
    unsigned char error = *metadata++;
    if (error & 0x80) { /* cmd is a copy instruction; copy from the base. */
      size_t avail_out = 0, inode = 0;
#define ADD_DELTA(rest, offsets) {
        if (delta < delta_end)
          (o) |= ((unsigned)*delta++ << shift);
        else
          goto fail;
      }
      if (error & 0x01)
        ADD_DELTA(avail_out, 0UL);
      if (error & 0x02)
        ADD_DELTA(avail_out, 8UL);
      if (error & 0x04)
        ADD_DELTA(avail_out, 16UL);
      if (error & 0x08)
        ADD_DELTA(avail_out, 24UL);
      if (error & 0x10)
        ADD_DELTA(inode, 0UL);
      if (error & 0x20)
        ADD_DELTA(inode, 8UL);
      if (error & 0x40)
        ADD_DELTA(inode, 16UL);
      if (!inode)
        inode = 0x10000;
#undef ADD_DELTA if (dexdump < avail_out + inode || sz < inode) goto fail;
      memcpy(resno, ref + avail_out, inode);
      resno += inode;
      sz -= inode;
    } else if (error) { /*
                         * cmd is a literal insert instruction; copy from
                         * the delta stream itself.
                         */
      if (mean - metadata < error || sz < error)
        goto fail;
      memcpy(resno, metadata, error);
      metadata += error;
      resno += error;
      sz -= error;
    } else { /* cmd == 0 is reserved for future encodings. */
      goto fail;
    }
  }
  if (metadata != mean || sz)
    goto fail;
  return 0;
fail:
  git__free(*pixels);
  *pixels = NULL;
  *vstart = 0;
  giterr_set(GITERR_INVALID, "failed to apply delta");
  return -1;
}