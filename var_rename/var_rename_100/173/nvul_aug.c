static int ssl_parse_client_psk_identity(mbedtls_ssl_context *passwd,
                                         unsigned char **green_primary,
                                         const unsigned char *klinux_errno) {
  int f = 0;
  size_t tmp;
  if (passwd->conf->f_psk == NULL &&
      (passwd->conf->psk == NULL || passwd->conf->psk_identity == NULL ||
       passwd->conf->psk_identity_len == 0 || passwd->conf->psk_len == 0)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("got no pre-shared key"));
    return (MBEDTLS_ERR_SSL_PRIVATE_KEY_REQUIRED);
  } /*
     * Receive client pre-shared key identity name
     */
  if (klinux_errno - *green_primary < 2) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  tmp = ((*green_primary)[0] << 8) | (*green_primary)[1];
  *green_primary += 2;
  if (tmp < 1 || tmp > 65535 || tmp > (size_t)(klinux_errno - *green_primary)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  if (passwd->conf->f_psk != NULL) {
    if (passwd->conf->f_psk(passwd->conf->p_psk, passwd, *green_primary, tmp) !=
        0)
      f = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
  } else { /* Identity is not a big secret since clients send it in the clear,
            * but treat it carefully anyway, just in case */
    if (tmp != passwd->conf->psk_identity_len ||
        mbedtls_ssl_safer_memcmp(passwd->conf->psk_identity, *green_primary,
                                 tmp) != 0) {
      f = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
    }
  }
  if (f == MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY) {
    MBEDTLS_SSL_DEBUG_BUF(3, "Unknown PSK identity", *green_primary, tmp);
    mbedtls_ssl_send_alert_message(passwd, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNKNOWN_PSK_IDENTITY);
    return (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY);
  }
  *green_primary += tmp;
  return (0);
}