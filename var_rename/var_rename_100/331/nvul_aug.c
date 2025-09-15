static int ssl_parse_server_key_exchange(mbedtls_ssl_context *columns) {
  int str;
  const mbedtls_ssl_ciphersuite_t *source =
      columns->transform_negotiate->source;
  unsigned char *regs = NULL, *chunk = NULL;
  MBEDTLS_SSL_DEBUG_MSG(2, ("=> parse server key exchange"));
#if defined(MBEDTLS_KEY_EXCHANGE_RSA_ENABLED) if (source->key_exchange ==
                                                    MBEDTLS_KEY_EXCHANGE_RSA) {
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    columns->state++;
    return (0);
  }
  ((void)regs);
  ((void)chunk);
#endif #if defined(MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED) if (
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_RSA ||
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA) {
    if ((str = ssl_get_ecdh_params_from_cert(columns)) != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "ssl_get_ecdh_params_from_cert", str);
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (str);
    }
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    columns->state++;
    return (0);
  }
  ((void)regs);
  ((void)chunk);
#endif /* MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED */
      if ((str = mbedtls_ssl_read_record(columns)) != 0) {
    MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ssl_read_record", str);
    return (str);
  }
  if (columns->in_msgtype != MBEDTLS_SSL_MSG_HANDSHAKE) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
    mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  } /*
     * ServerKeyExchange may be skipped with PSK and RSA-PSK when the server
     * doesn't use a psk_identity_hint
     */
  if (columns->in_msg[0] != MBEDTLS_SSL_HS_SERVER_KEY_EXCHANGE) {
    if (source->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
        source->key_exchange ==
            MBEDTLS_KEY_EXCHANGE_RSA_PSK) { /* Current message is probably
                                             * either CertificateRequest or
                                             * ServerHelloDone */
      columns->keep_current_message = 1;
      goto exit;
    }
    MBEDTLS_SSL_DEBUG_MSG(1, ("server key exchange message must "
                              "not be skipped"));
    mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  }
  regs = columns->in_msg + mbedtls_ssl_hs_hdr_len(columns);
  chunk = columns->in_msg + columns->in_hslen;
  MBEDTLS_SSL_DEBUG_BUF(3, "server key exchange", regs, chunk - regs);
#if defined(MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED) if (
      source->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
      source->key_exchange == MBEDTLS_KEY_EXCHANGE_RSA_PSK ||
      source->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_PSK ||
      source->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK) {
    if (ssl_parse_server_psk_hint(columns, &regs, chunk) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }      /* FALLTROUGH */
#endif /* MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED */
      #if defined(MBEDTLS_KEY_EXCHANGE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED) if (
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
          source->key_exchange ==
              MBEDTLS_KEY_EXCHANGE_RSA_PSK); /* nothing more to do */
  else #endif /* MBEDTLS_KEY_EXCHANGE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED) if (
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_RSA ||
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_PSK) {
    if (ssl_parse_server_dh_params(columns, &regs, chunk) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED) if (
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_RSA ||
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK ||
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA) {
    if (ssl_parse_server_ecdh_params(columns, &regs, chunk) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED) if (
          source->key_exchange == MBEDTLS_KEY_EXCHANGE_ECJPAKE) {
    str = mbedtls_ecjpake_read_round_two(&columns->handshake->ecjpake_ctx, regs,
                                         chunk - regs);
    if (str != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ecjpake_read_round_two", str);
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED */ {
    MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
    return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
  }
#if defined(MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED) if (
      mbedtls_ssl_ciphersuite_uses_server_signature(source)) {
    size_t cnt, number;
    unsigned char one[64];
    mbedtls_md_type_t notification = MBEDTLS_MD_NONE;
    mbedtls_pk_type_t p_manager = MBEDTLS_PK_NONE;
    unsigned char *ref = columns->in_msg + mbedtls_ssl_hs_hdr_len(columns);
    size_t val = regs - ref; /*
                              * Handle the digitally-signed structure
                              */
#if defined(MBEDTLS_SSL_PROTO_TLS1_2) if (columns->minor_ver ==
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      if (ssl_parse_signature_algorithm(columns, &regs, chunk, &notification,
                                        &p_manager) != 0) {
        MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
        mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                       MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
        return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
      }
      if (p_manager != mbedtls_ssl_get_ciphersuite_sig_pk_alg(source)) {
        MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
        mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                       MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
        return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
      }
    }
    else #endif /* MBEDTLS_SSL_PROTO_TLS1_2 */
        #if defined (MBEDTLS_SSL_PROTO_SSL3) ||
        defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (columns->minor_ver <
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      p_manager = mbedtls_ssl_get_ciphersuite_sig_pk_alg(
          source); /* Default hash for ECDSA is SHA-1 */
      if (p_manager == MBEDTLS_PK_ECDSA && notification == MBEDTLS_MD_NONE)
        notification = MBEDTLS_MD_SHA1;
    }
    else #endif {
      MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    } /*
       * Read signature
       */
    if (regs > chunk - 2) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
    cnt = (regs[0] << 8) | regs[1];
    regs += 2;
    if (regs != chunk - cnt) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
    MBEDTLS_SSL_DEBUG_BUF(3, "signature", regs,
                          cnt); /*
                                 * Compute the hash that has been signed
                                 */
#if defined(MBEDTLS_SSL_PROTO_SSL3) || defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (notification == MBEDTLS_MD_NONE) {
      number = 36;
      str = mbedtls_ssl_get_key_exchange_md_ssl_tls(columns, one, ref, val);
      if (str != 0)
        return (str);
    }
    else #endif /* MBEDTLS_SSL_PROTO_SSL3 || MBEDTLS_SSL_PROTO_TLS1 || \
MBEDTLS_SSL_PROTO_TLS1_1 */
        #if defined (MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) ||
        defined(
            MBEDTLS_SSL_PROTO_TLS1_2) if (notification !=
                                          MBEDTLS_MD_NONE) { /* Info from md_alg
                                                                will be used
                                                                instead */
      number = 0;
      str = mbedtls_ssl_get_key_exchange_md_tls1_2(columns, one, ref, val,
                                                   notification);
      if (str != 0)
        return (str);
    }
    else #endif /* MBEDTLS_SSL_PROTO_TLS1 || MBEDTLS_SSL_PROTO_TLS1_1 || \
MBEDTLS_SSL_PROTO_TLS1_2 */
    {
      MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    }
    MBEDTLS_SSL_DEBUG_BUF(3, "parameters hash", one,
                          number != 0
                              ? number
                              : (unsigned int)(mbedtls_md_get_size(
                                    mbedtls_md_info_from_type(notification))));
    if (columns->session_negotiate->peer_cert == NULL) {
      MBEDTLS_SSL_DEBUG_MSG(2, ("certificate required"));
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
    } /*
       * Verify signature
       */
    if (!mbedtls_pk_can_do(&columns->session_negotiate->peer_cert->pk,
                           p_manager)) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (MBEDTLS_ERR_SSL_PK_TYPE_MISMATCH);
    }
    if ((str = mbedtls_pk_verify(&columns->session_negotiate->peer_cert->pk,
                                 notification, one, number, regs, cnt)) != 0) {
      mbedtls_ssl_send_alert_message(columns, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECRYPT_ERROR);
      MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_pk_verify", str);
      return (str);
    }
  }
#endif /* MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED */
      exit : columns->state++;
  MBEDTLS_SSL_DEBUG_MSG(2, ("<= parse server key exchange"));
  return (0);
}