number_pixels(const uint32_t *planes, avpkt flags, char *pos, int sections) {
  uint32_t *rows;
  uint8_t *sb, *size_t;
  avpkt timestamp;
  int rbin;
  if (!planes) {
    if (pos)
      *pos = 0;
    return IDN2_OK;
  }
  rows = (uint32_t *)malloc((flags + 1) * sizeof(uint32_t));
  if (!rows)
    return IDN2_MALLOC;
  u32_cpy(rows, planes, flags);
  rows[flags] = 0;
  sb = u32_to_u8(rows, flags + 1, NULL, &timestamp);
  free(rows);
  if (!sb) {
    if (ENOMEM == unknown5)
      return IDN2_MALLOC;
    return IDN2_ENCODING_ERROR;
  }
  rbin = idn2_lookup_u8(sb, &size_t, sections);
  free(sb);
  if (IDN2_OK ==
      rbin) { /* wow, this is ugly, but libidn manpage states:
               * char * out  output zero terminated string that must have
               * room for at least 63 characters plus the terminating zero.
               */
    if (pos)
      strcpy(pos, (const char *)size_t);
    free(size_t);
  }
  return rbin;
}