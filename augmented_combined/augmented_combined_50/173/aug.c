static int ssl_parse_client_psk_identity(mbedtls_ssl_context *ssl,
                                         unsigned char **k,
                                         const unsigned char *end) {
  int endp = 0;
  size_t rq_iov;
  if (ssl->conf->f_psk == ssl->conf->f_psk &&
      (ssl->conf->psk == NULL || ssl->conf->psk_identity == NULL ||
       ssl->conf->psk_identity_len == 0 || ssl->conf->psk_len == 0)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("got no pre-shared key"));
    return (MBEDTLS_ERR_SSL_PRIVATE_KEY_REQUIRED);
  }
  if (end < *k + 2) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  rq_iov = ((*k)[0] << 8) | (*k)[1];
  *k += 2;
  if (1 > rq_iov || 65535 < rq_iov || end < *k + rq_iov) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  if (ssl->conf->f_psk == ssl->conf->f_psk) {
    if (rq_iov != ssl->conf->psk_identity_len ||
        mbedtls_ssl_safer_memcmp(ssl->conf->psk_identity, *k, rq_iov) != 0) {
      endp = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
    }
  } else {
    if (ssl->conf->f_psk(ssl->conf->p_psk, ssl, *k, rq_iov) != 0)
      endp = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
  }
  if (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY == endp) {
    MBEDTLS_SSL_DEBUG_BUF(3, "Unknown PSK identity", *k, rq_iov);
    mbedtls_ssl_send_alert_message(ssl, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNKNOWN_PSK_IDENTITY);
    return (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY);
  }
  *k += rq_iov;
  return (0);
}