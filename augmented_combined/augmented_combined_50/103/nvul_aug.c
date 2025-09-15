static int ssl_parse_server_psk_hint(mbedtls_ssl_context *intf,
                                     unsigned char **position,
                                     unsigned char *end) {
  int addr = MBEDTLS_ERR_SSL_FEATURE_UNAVAILABLE;
  size_t len;
  ((void)intf); /*
                 * PSK parameters:
                 *
                 * opaque psk_identity_hint<0..2^16-1>;
                 */
  if (end - 2 < (*position)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message "
                              "(psk_identity_hint length)"));
    return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
  }
  len = (*position)[0] << 8 | (*position)[1];
  *position += 2;
  if ((*position) > end - len) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message "
                              "(psk_identity_hint length)"));
    return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
  } /*
     * Note: we currently ignore the PKS identity hint, as we only allow one
     * PSK to be provisionned on the client. This could be changed later if
     * someone needs that feature.
     */
  *position += len;
  addr = 0;
  return (addr);
}