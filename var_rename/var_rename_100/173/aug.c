static int ssl_parse_client_psk_identity(mbedtls_ssl_context *y1,
                                         unsigned char **iter,
                                         const unsigned char *map) {
  int width = 0;
  size_t pdev;
  if (y1->conf->f_psk == NULL &&
      (y1->conf->psk == NULL || y1->conf->psk_identity == NULL ||
       y1->conf->psk_identity_len == 0 || y1->conf->psk_len == 0)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("got no pre-shared key"));
    return (MBEDTLS_ERR_SSL_PRIVATE_KEY_REQUIRED);
  } /*
     * Receive client pre-shared key identity name
     */
  if (*iter + 2 > map) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  pdev = ((*iter)[0] << 8) | (*iter)[1];
  *iter += 2;
  if (pdev < 1 || pdev > 65535 || *iter + pdev > map) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  if (y1->conf->f_psk != NULL) {
    if (y1->conf->f_psk(y1->conf->p_psk, y1, *iter, pdev) != 0)
      width = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
  } else { /* Identity is not a big secret since clients send it in the clear,
            * but treat it carefully anyway, just in case */
    if (pdev != y1->conf->psk_identity_len ||
        mbedtls_ssl_safer_memcmp(y1->conf->psk_identity, *iter, pdev) != 0) {
      width = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
    }
  }
  if (width == MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY) {
    MBEDTLS_SSL_DEBUG_BUF(3, "Unknown PSK identity", *iter, pdev);
    mbedtls_ssl_send_alert_message(y1, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNKNOWN_PSK_IDENTITY);
    return (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY);
  }
  *iter += pdev;
  return (0);
}