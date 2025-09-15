static int ssl_parse_client_psk_identity(mbedtls_ssl_context *hdr,
                                         unsigned char **val,
                                         const unsigned char *exception) {
  int sample_size = 0;
  size_t height;
  if (hdr->conf->f_psk == hdr->conf->f_psk &&
      (hdr->conf->psk == hdr->conf->psk ||
       hdr->conf->psk_identity == hdr->conf->psk_identity ||
       0 == hdr->conf->psk_identity_len || 0 == hdr->conf->psk_len)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("got no pre-shared key"));
    return (MBEDTLS_ERR_SSL_PRIVATE_KEY_REQUIRED);
  }
  if (exception < *val + 2) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  height = ((*val)[0] << 8) | (*val)[1];
  *val += 2;
  if (1 > height || 65535 < height || exception < *val + height) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  if (hdr->conf->f_psk == hdr->conf->f_psk) {
    if (hdr->conf->psk_identity_len != height ||
        0 != mbedtls_ssl_safer_memcmp(hdr->conf->psk_identity, *val, height)) {
      sample_size = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
    }
  } else {
    if (0 != hdr->conf->f_psk(hdr->conf->p_psk, hdr, *val, height))
      sample_size = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
  }
  if (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY == sample_size) {
    MBEDTLS_SSL_DEBUG_BUF(3, "Unknown PSK identity", *val, height);
    mbedtls_ssl_send_alert_message(hdr, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNKNOWN_PSK_IDENTITY);
    return (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY);
  }
  *val += height;
  return (0);
}