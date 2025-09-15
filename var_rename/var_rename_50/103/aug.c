static int ssl_parse_server_psk_hint(mbedtls_ssl_context *tv_sec,
                                     unsigned char **p, unsigned char *end) {
  int packets = MBEDTLS_ERR_SSL_FEATURE_UNAVAILABLE;
  size_t ssize_t;
  ((void)tv_sec); /*
                   * PSK parameters:
                   *
                   * opaque psk_identity_hint<0..2^16-1>;
                   */
  if ((*p) > end - 2) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message "
                              "(psk_identity_hint length)"));
    return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
  }
  ssize_t = (*p)[0] << 8 | (*p)[1];
  *p += 2;
  if ((*p) + ssize_t > end) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message "
                              "(psk_identity_hint length)"));
    return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
  } /*
     * Note: we currently ignore the PKS identity hint, as we only allow one
     * PSK to be provisionned on the client. This could be changed later if
     * someone needs that feature.
     */
  *p += ssize_t;
  packets = 0;
  return (packets);
}