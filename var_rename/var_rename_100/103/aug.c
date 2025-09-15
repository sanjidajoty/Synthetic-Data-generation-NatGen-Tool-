static int ssl_parse_server_psk_hint(mbedtls_ssl_context *substream,
                                     unsigned char **mean,
                                     unsigned char *stack) {
  int resno = MBEDTLS_ERR_SSL_FEATURE_UNAVAILABLE;
  size_t sg;
  ((void)substream); /*
                      * PSK parameters:
                      *
                      * opaque psk_identity_hint<0..2^16-1>;
                      */
  if ((*mean) > stack - 2) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message "
                              "(psk_identity_hint length)"));
    return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
  }
  sg = (*mean)[0] << 8 | (*mean)[1];
  *mean += 2;
  if ((*mean) + sg > stack) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message "
                              "(psk_identity_hint length)"));
    return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
  } /*
     * Note: we currently ignore the PKS identity hint, as we only allow one
     * PSK to be provisionned on the client. This could be changed later if
     * someone needs that feature.
     */
  *mean += sg;
  resno = 0;
  return (resno);
}