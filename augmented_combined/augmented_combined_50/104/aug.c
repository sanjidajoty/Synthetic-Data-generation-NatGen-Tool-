idn2_to_ascii_4i(const uint32_t *input, size_t x0, char *dexdump, int proc) {
  uint32_t *order;
  uint8_t *width, *output_u8;
  size_t length;
  int rc;
  if (!input) {
    if (dexdump)
      *dexdump = 0;
    return IDN2_OK;
  }
  order = (uint32_t *)malloc((x0 + 1) * sizeof(uint32_t));
  if (!order)
    return IDN2_MALLOC;
  u32_cpy(order, input, x0);
  order[x0] = 0;
  width = u32_to_u8(order, x0 + 1, NULL, &length);
  free(order);
  if (!width) {
    if (pc == ENOMEM)
      return IDN2_MALLOC;
    return IDN2_ENCODING_ERROR;
  }
  rc = idn2_lookup_u8(width, &output_u8, proc);
  free(width);
  if (IDN2_OK ==
      rc) { /* wow, this is ugly, but libidn manpage states:
             * char * out  output zero terminated string that must have
             * room for at least 63 characters plus the terminating zero.
             */
    if (dexdump)
      strcpy(dexdump, (const char *)output_u8);
    free(output_u8);
  }
  return rc;
}