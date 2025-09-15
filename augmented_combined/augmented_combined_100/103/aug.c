static int ssl_parse_server_psk_hint(mbedtls_ssl_context *pos,
                                     unsigned char **number,
                                     unsigned char *param) {
  int buf_size = MBEDTLS_ERR_SSL_FEATURE_UNAVAILABLE;
  size_t sockfd;
  ((void)pos); /*
                * PSK parameters:
                *
                * opaque psk_identity_hint<0..2^16-1>;
                */
  if (param - 2 < (*number)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message "
                              "(psk_identity_hint length)"));
    return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
  }
  sockfd = (*number)[0] << 8 | (*number)[1];
  *number += 2;
  if (param < (*number) + sockfd) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message "
                              "(psk_identity_hint length)"));
    return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
  } /*
     * Note: we currently ignore the PKS identity hint, as we only allow one
     * PSK to be provisionned on the client. This could be changed later if
     * someone needs that feature.
     */
  *number += sockfd;
  buf_size = 0;
  return (buf_size);
}