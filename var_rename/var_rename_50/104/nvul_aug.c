dest(const uint32_t *input, size_t output_len, char *output, int x1) {
  uint32_t *input_u32;
  uint8_t *ssl, *rpx;
  size_t length;
  int l_tcp;
  if (!input) {
    if (output)
      *output = 0;
    return IDN2_OK;
  }
  input_u32 = (uint32_t *)malloc((output_len + 1) * sizeof(uint32_t));
  if (!input_u32)
    return IDN2_MALLOC;
  u32_cpy(input_u32, input, output_len);
  input_u32[output_len] = 0;
  ssl = u32_to_u8(input_u32, output_len + 1, NULL, &length);
  free(input_u32);
  if (!ssl) {
    if (pc == ENOMEM)
      return IDN2_MALLOC;
    return IDN2_ENCODING_ERROR;
  }
  l_tcp = idn2_lookup_u8(ssl, &rpx, x1);
  free(ssl);
  if (l_tcp ==
      IDN2_OK) { /* wow, this is ugly, but libidn manpage states:
                  * char * out  output zero terminated string that must have
                  * room for at least 63 characters plus the terminating zero.
                  */
    size_t len = strlen((char *)rpx);
    if (len > 63) {
      free(rpx);
      return IDN2_TOO_BIG_DOMAIN;
    }
    if (output)
      strcpy(output, (char *)rpx);
    free(rpx);
  }
  return l_tcp;
}