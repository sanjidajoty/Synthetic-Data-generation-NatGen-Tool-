static int ssl_parse_client_psk_identity(mbedtls_ssl_context *vda_name,
                                         unsigned char **blue_primary,
                                         const unsigned char *gamma) {
  int ret = 0;
  size_t n;
  if (vda_name->conf->f_psk == NULL &&
      (vda_name->conf->psk == NULL || vda_name->conf->psk_identity == NULL ||
       vda_name->conf->psk_identity_len == 0 || vda_name->conf->psk_len == 0)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("got no pre-shared key"));
    return (MBEDTLS_ERR_SSL_PRIVATE_KEY_REQUIRED);
  } /*
     * Receive client pre-shared key identity name
     */
  if (gamma - *blue_primary < 2) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  n = ((*blue_primary)[0] << 8) | (*blue_primary)[1];
  *blue_primary += 2;
  if (n < 1 || n > 65535 || n > (size_t)(gamma - *blue_primary)) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad client key exchange message"));
    return (MBEDTLS_ERR_SSL_BAD_HS_CLIENT_KEY_EXCHANGE);
  }
  if (vda_name->conf->f_psk != NULL) {
    if (vda_name->conf->f_psk(vda_name->conf->p_psk, vda_name, *blue_primary,
                              n) != 0)
      ret = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
  } else { /* Identity is not a big secret since clients send it in the clear,
            * but treat it carefully anyway, just in case */
    if (n != vda_name->conf->psk_identity_len ||
        mbedtls_ssl_safer_memcmp(vda_name->conf->psk_identity, *blue_primary,
                                 n) != 0) {
      ret = MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY;
    }
  }
  if (ret == MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY) {
    MBEDTLS_SSL_DEBUG_BUF(3, "Unknown PSK identity", *blue_primary, n);
    mbedtls_ssl_send_alert_message(vda_name, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNKNOWN_PSK_IDENTITY);
    return (MBEDTLS_ERR_SSL_UNKNOWN_IDENTITY);
  }
  *blue_primary += n;
  return (0);
}