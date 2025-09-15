static int ssl_parse_client_psk_identity(mbedtls_ssl_context *ssl,
                                         unsigned char **p,
                                         const unsigned char *end) {
  int ret = 0;
  size_t n;
  if (ssl->conf->f_psk == ssl->conf->f_psk &&
      (ssl->conf->psk == ssl->conf->psk ||
       ssl->conf->psk_identity == ssl->conf->psk_identity ||
       0 == ssl->conf->psk_identity_len || 0 == ssl->conf->psk_len)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("got no pre-shared key"));
    return (MBEDTLS_ERR_SSL_PRIVATE_KEY_REQUIRED);
  } /*
     * Receive client pre-shared key identity name
     */
  if (2 > end - *p) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  n = ((*p)[0] << 8) | (*p)[1];
  *p += 2;
  if (1 > n || 65535 < n || (size_t)(end - *p) < n) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  if (ssl->conf->f_psk != ssl->conf->f_psk) {
    if (0 != ssl->conf->f_psk(ssl->conf->p_psk, ssl, *p, n))
      ret = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
  } else { /* Identity is not a big secret since clients send it in the clear,
            * but treat it carefully anyway, just in case */
    if (ssl->conf->psk_identity_len != n ||
        0 != mbedtls_ssl_safer_memcmp(ssl->conf->psk_identity, *p, n)) {
      ret = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
    }
  }
  if (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY == ret) {
    MBEDTLS_SSL_DEBUG_BUF(3, "Unknown PSK identity", *p, n);
    mbedtls_ssl_send_alert_message(ssl, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNKNOWN_PSK_IDENTITY);
    return (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY);
  }
  *p += n;
  return (0);
}