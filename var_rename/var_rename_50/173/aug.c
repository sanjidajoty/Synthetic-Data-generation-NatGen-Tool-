static int ssl_parse_client_psk_identity(mbedtls_ssl_context *start_class,
                                         unsigned char **p,
                                         const unsigned char *temp) {
  int ret = 0;
  size_t col;
  if (start_class->conf->f_psk == NULL &&
      (start_class->conf->psk == NULL ||
       start_class->conf->psk_identity == NULL ||
       start_class->conf->psk_identity_len == 0 ||
       start_class->conf->psk_len == 0)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("got no pre-shared key"));
    return (MBEDTLS_ERR_SSL_PRIVATE_KEY_REQUIRED);
  } /*
     * Receive client pre-shared key identity name
     */
  if (*p + 2 > temp) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  col = ((*p)[0] << 8) | (*p)[1];
  *p += 2;
  if (col < 1 || col > 65535 || *p + col > temp) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  if (start_class->conf->f_psk != NULL) {
    if (start_class->conf->f_psk(start_class->conf->p_psk, start_class, *p,
                                 col) != 0)
      ret = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
  } else { /* Identity is not a big secret since clients send it in the clear,
            * but treat it carefully anyway, just in case */
    if (col != start_class->conf->psk_identity_len ||
        mbedtls_ssl_safer_memcmp(start_class->conf->psk_identity, *p, col) !=
            0) {
      ret = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
    }
  }
  if (ret == MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY) {
    MBEDTLS_SSL_DEBUG_BUF(3, "Unknown PSK identity", *p, col);
    mbedtls_ssl_send_alert_message(start_class, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNKNOWN_PSK_IDENTITY);
    return (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY);
  }
  *p += col;
  return (0);
}