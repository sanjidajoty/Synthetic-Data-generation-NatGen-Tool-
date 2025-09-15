static int ssl_parse_server_key_exchange(mbedtls_ssl_context *buffer) {
  int nr_pages;
  const mbedtls_ssl_ciphersuite_t *uint32_t =
      buffer->transform_negotiate->uint32_t;
  unsigned char *p = NULL, *buf_size = NULL;
  MBEDTLS_SSL_DEBUG_MSG(2, ("=> parse server key exchange"));
#if defined(MBEDTLS_KEY_EXCHANGE_RSA_ENABLED) if (uint32_t->key_exchange ==
                                                    MBEDTLS_KEY_EXCHANGE_RSA) {
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    buffer->state++;
    return (0);
  }
  ((void)p);
  ((void)buf_size);
#endif #if defined(MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED) if (
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_RSA ||
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA) {
    if ((nr_pages = ssl_get_ecdh_params_from_cert(buffer)) != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "ssl_get_ecdh_params_from_cert", nr_pages);
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (nr_pages);
    }
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    buffer->state++;
    return (0);
  }
  ((void)p);
  ((void)buf_size);
#endif /* MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED */
      if ((nr_pages = mbedtls_ssl_read_record(buffer)) != 0) {
    MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ssl_read_record", nr_pages);
    return (nr_pages);
  }
  if (buffer->in_msgtype != MBEDTLS_SSL_MSG_HANDSHAKE) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
    mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  } /*
     * ServerKeyExchange may be skipped with PSK and RSA-PSK when the server
     * doesn't use a psk_identity_hint
     */
  if (buffer->in_msg[0] != MBEDTLS_SSL_HS_SERVER_KEY_EXCHANGE) {
    if (uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
        uint32_t->key_exchange ==
            MBEDTLS_KEY_EXCHANGE_RSA_PSK) { /* Current message is probably
                                             * either CertificateRequest or
                                             * ServerHelloDone */
      buffer->keep_current_message = 1;
      goto exit;
    }
    MBEDTLS_SSL_DEBUG_MSG(1, ("server key exchange message must "
                              "not be skipped"));
    mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  }
  p = buffer->in_msg + mbedtls_ssl_hs_hdr_len(buffer);
  buf_size = buffer->in_msg + buffer->in_hslen;
  MBEDTLS_SSL_DEBUG_BUF(3, "server key exchange", p, buf_size - p);
#if defined(MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED) if (
      uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
      uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_RSA_PSK ||
      uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_PSK ||
      uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK) {
    if (ssl_parse_server_psk_hint(buffer, &p, buf_size) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }      /* FALLTROUGH */
#endif /* MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED */
      #if defined(MBEDTLS_KEY_EXCHANGE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED) if (
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
          uint32_t->key_exchange ==
              MBEDTLS_KEY_EXCHANGE_RSA_PSK); /* nothing more to do */
  else #endif /* MBEDTLS_KEY_EXCHANGE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED) if (
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_RSA ||
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_PSK) {
    if (ssl_parse_server_dh_params(buffer, &p, buf_size) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED) if (
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_RSA ||
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK ||
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA) {
    if (ssl_parse_server_ecdh_params(buffer, &p, buf_size) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED) if (
          uint32_t->key_exchange == MBEDTLS_KEY_EXCHANGE_ECJPAKE) {
    nr_pages = mbedtls_ecjpake_read_round_two(&buffer->handshake->ecjpake_ctx,
                                              p, buf_size - p);
    if (nr_pages != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ecjpake_read_round_two", nr_pages);
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED */ {
    MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
    return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
  }
#if defined(MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED) if (
      mbedtls_ssl_ciphersuite_uses_server_signature(uint32_t)) {
    size_t sig_len, hashlen;
    unsigned char hash[64];
    mbedtls_md_type_t version_number = MBEDTLS_MD_NONE;
    mbedtls_pk_type_t pk_alg = MBEDTLS_PK_NONE;
    unsigned char *np = buffer->in_msg + mbedtls_ssl_hs_hdr_len(buffer);
    size_t params_len = p - np; /*
                                 * Handle the digitally-signed structure
                                 */
#if defined(MBEDTLS_SSL_PROTO_TLS1_2) if (buffer->minor_ver ==
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      if (ssl_parse_signature_algorithm(buffer, &p, buf_size, &version_number,
                                        &pk_alg) != 0) {
        MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
        mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                       MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
        return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
      }
      if (pk_alg != mbedtls_ssl_get_ciphersuite_sig_pk_alg(uint32_t)) {
        MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
        mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                       MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
        return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
      }
    }
    else #endif /* MBEDTLS_SSL_PROTO_TLS1_2 */
        #if defined (MBEDTLS_SSL_PROTO_SSL3) ||
        defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (buffer->minor_ver <
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      pk_alg = mbedtls_ssl_get_ciphersuite_sig_pk_alg(
          uint32_t); /* Default hash for ECDSA is SHA-1 */
      if (pk_alg == MBEDTLS_PK_ECDSA && version_number == MBEDTLS_MD_NONE)
        version_number = MBEDTLS_MD_SHA1;
    }
    else #endif {
      MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    } /*
       * Read signature
       */
    if (p > buf_size - 2) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
    sig_len = (p[0] << 8) | p[1];
    p += 2;
    if (p != buf_size - sig_len) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
    MBEDTLS_SSL_DEBUG_BUF(3, "signature", p,
                          sig_len); /*
                                     * Compute the hash that has been signed
                                     */
#if defined(MBEDTLS_SSL_PROTO_SSL3) || defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (version_number ==
                                              MBEDTLS_MD_NONE) {
      hashlen = 36;
      nr_pages =
          mbedtls_ssl_get_key_exchange_md_ssl_tls(buffer, hash, np, params_len);
      if (nr_pages != 0)
        return (nr_pages);
    }
    else #endif /* MBEDTLS_SSL_PROTO_SSL3 || MBEDTLS_SSL_PROTO_TLS1 || \
MBEDTLS_SSL_PROTO_TLS1_1 */
        #if defined (MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) ||
        defined(
            MBEDTLS_SSL_PROTO_TLS1_2) if (version_number !=
                                          MBEDTLS_MD_NONE) { /* Info from md_alg
                                                                will be used
                                                                instead */
      hashlen = 0;
      nr_pages = mbedtls_ssl_get_key_exchange_md_tls1_2(
          buffer, hash, np, params_len, version_number);
      if (nr_pages != 0)
        return (nr_pages);
    }
    else #endif /* MBEDTLS_SSL_PROTO_TLS1 || MBEDTLS_SSL_PROTO_TLS1_1 || \
MBEDTLS_SSL_PROTO_TLS1_2 */
    {
      MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    }
    MBEDTLS_SSL_DEBUG_BUF(
        3, "parameters hash", hash,
        hashlen != 0 ? hashlen
                     : (unsigned int)(mbedtls_md_get_size(
                           mbedtls_md_info_from_type(version_number))));
    if (buffer->session_negotiate->peer_cert == NULL) {
      MBEDTLS_SSL_DEBUG_MSG(2, ("certificate required"));
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
    } /*
       * Verify signature
       */
    if (!mbedtls_pk_can_do(&buffer->session_negotiate->peer_cert->pk, pk_alg)) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (MBEDTLS_ERR_SSL_PK_TYPE_MISMATCH);
    }
    if ((nr_pages = mbedtls_pk_verify(&buffer->session_negotiate->peer_cert->pk,
                                      version_number, hash, hashlen, p,
                                      sig_len)) != 0) {
      mbedtls_ssl_send_alert_message(buffer, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECRYPT_ERROR);
      MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_pk_verify", nr_pages);
      return (nr_pages);
    }
  }
#endif /* MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED */
      exit : buffer->state++;
  MBEDTLS_SSL_DEBUG_MSG(2, ("<= parse server key exchange"));
  return (0);
}