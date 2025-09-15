static int ssl_parse_server_key_exchange(mbedtls_ssl_context *rq_nvec) {
  int threshold_view;
  const mbedtls_ssl_ciphersuite_t *dest = rq_nvec->transform_negotiate->dest;
  unsigned char *p = NULL, *end = NULL;
  MBEDTLS_SSL_DEBUG_MSG(2, ("=> parse server key exchange"));
#if defined(MBEDTLS_KEY_EXCHANGE_RSA_ENABLED) if (dest->key_exchange ==
                                                    MBEDTLS_KEY_EXCHANGE_RSA) {
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    rq_nvec->state++;
    return (0);
  }
  ((void)p);
  ((void)end);
#endif #if defined(MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED) if (
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_RSA ||
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA) {
    if ((threshold_view = ssl_get_ecdh_params_from_cert(rq_nvec)) != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "ssl_get_ecdh_params_from_cert", threshold_view);
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (threshold_view);
    }
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    rq_nvec->state++;
    return (0);
  }
  ((void)p);
  ((void)end);
#endif /* MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED */
      if ((threshold_view = mbedtls_ssl_read_record(rq_nvec)) != 0) {
    MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ssl_read_record", threshold_view);
    return (threshold_view);
  }
  if (rq_nvec->in_msgtype != MBEDTLS_SSL_MSG_HANDSHAKE) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
    mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  } /*
     * ServerKeyExchange may be skipped with PSK and RSA-PSK when the server
     * doesn't use a psk_identity_hint
     */
  if (rq_nvec->in_msg[0] != MBEDTLS_SSL_HS_SERVER_KEY_EXCHANGE) {
    if (dest->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
        dest->key_exchange ==
            MBEDTLS_KEY_EXCHANGE_RSA_PSK) { /* Current message is probably
                                             * either CertificateRequest or
                                             * ServerHelloDone */
      rq_nvec->keep_current_message = 1;
      goto exit;
    }
    MBEDTLS_SSL_DEBUG_MSG(1, ("server key exchange message must "
                              "not be skipped"));
    mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  }
  p = rq_nvec->in_msg + mbedtls_ssl_hs_hdr_len(rq_nvec);
  end = rq_nvec->in_msg + rq_nvec->in_hslen;
  MBEDTLS_SSL_DEBUG_BUF(3, "server key exchange", p, end - p);
#if defined(MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED) if (
      dest->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
      dest->key_exchange == MBEDTLS_KEY_EXCHANGE_RSA_PSK ||
      dest->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_PSK ||
      dest->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK) {
    if (ssl_parse_server_psk_hint(rq_nvec, &p, end) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }      /* FALLTROUGH */
#endif /* MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED */
      #if defined(MBEDTLS_KEY_EXCHANGE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED) if (
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
          dest->key_exchange ==
              MBEDTLS_KEY_EXCHANGE_RSA_PSK); /* nothing more to do */
  else #endif /* MBEDTLS_KEY_EXCHANGE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED) if (
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_RSA ||
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_PSK) {
    if (ssl_parse_server_dh_params(rq_nvec, &p, end) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED) if (
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_RSA ||
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK ||
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA) {
    if (ssl_parse_server_ecdh_params(rq_nvec, &p, end) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED) if (
          dest->key_exchange == MBEDTLS_KEY_EXCHANGE_ECJPAKE) {
    threshold_view = mbedtls_ecjpake_read_round_two(
        &rq_nvec->handshake->ecjpake_ctx, p, end - p);
    if (threshold_view != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ecjpake_read_round_two",
                            threshold_view);
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED */ {
    MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
    return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
  }
#if defined(MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED) if (
      mbedtls_ssl_ciphersuite_uses_server_signature(dest)) {
    size_t sig_len, hashlen;
    unsigned char hash[64];
    mbedtls_md_type_t unique_file = MBEDTLS_MD_NONE;
    mbedtls_pk_type_t field = MBEDTLS_PK_NONE;
    unsigned char *mask = rq_nvec->in_msg + mbedtls_ssl_hs_hdr_len(rq_nvec);
    size_t params_len = p - mask; /*
                                   * Handle the digitally-signed structure
                                   */
#if defined(MBEDTLS_SSL_PROTO_TLS1_2) if (rq_nvec->minor_ver ==
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      if (ssl_parse_signature_algorithm(rq_nvec, &p, end, &unique_file,
                                        &field) != 0) {
        MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
        mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                       MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
        return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
      }
      if (field != mbedtls_ssl_get_ciphersuite_sig_pk_alg(dest)) {
        MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
        mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                       MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
        return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
      }
    }
    else #endif /* MBEDTLS_SSL_PROTO_TLS1_2 */
        #if defined (MBEDTLS_SSL_PROTO_SSL3) ||
        defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (rq_nvec->minor_ver <
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      field = mbedtls_ssl_get_ciphersuite_sig_pk_alg(
          dest); /* Default hash for ECDSA is SHA-1 */
      if (field == MBEDTLS_PK_ECDSA && unique_file == MBEDTLS_MD_NONE)
        unique_file = MBEDTLS_MD_SHA1;
    }
    else #endif {
      MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    } /*
       * Read signature
       */
    if (p > end - 2) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
    sig_len = (p[0] << 8) | p[1];
    p += 2;
    if (end != p + sig_len) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
    MBEDTLS_SSL_DEBUG_BUF(3, "signature", p,
                          sig_len); /*
                                     * Compute the hash that has been signed
                                     */
#if defined(MBEDTLS_SSL_PROTO_SSL3) || defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (unique_file == MBEDTLS_MD_NONE) {
      hashlen = 36;
      threshold_view = mbedtls_ssl_get_key_exchange_md_ssl_tls(
          rq_nvec, hash, mask, params_len);
      if (threshold_view != 0)
        return (threshold_view);
    }
    else #endif /* MBEDTLS_SSL_PROTO_SSL3 || MBEDTLS_SSL_PROTO_TLS1 || \
MBEDTLS_SSL_PROTO_TLS1_1 */
        #if defined (MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) ||
        defined(
            MBEDTLS_SSL_PROTO_TLS1_2) if (unique_file !=
                                          MBEDTLS_MD_NONE) { /* Info from md_alg
                                                                will be used
                                                                instead */
      hashlen = 0;
      threshold_view = mbedtls_ssl_get_key_exchange_md_tls1_2(
          rq_nvec, hash, mask, params_len, unique_file);
      if (threshold_view != 0)
        return (threshold_view);
    }
    else #endif /* MBEDTLS_SSL_PROTO_TLS1 || MBEDTLS_SSL_PROTO_TLS1_1 || \
MBEDTLS_SSL_PROTO_TLS1_2 */
    {
      MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    }
    MBEDTLS_SSL_DEBUG_BUF(3, "parameters hash", hash,
                          hashlen != 0
                              ? hashlen
                              : (unsigned int)(mbedtls_md_get_size(
                                    mbedtls_md_info_from_type(unique_file))));
    if (rq_nvec->session_negotiate->peer_cert == NULL) {
      MBEDTLS_SSL_DEBUG_MSG(2, ("certificate required"));
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
    } /*
       * Verify signature
       */
    if (!mbedtls_pk_can_do(&rq_nvec->session_negotiate->peer_cert->pk, field)) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (MBEDTLS_ERR_SSL_PK_TYPE_MISMATCH);
    }
    if ((threshold_view =
             mbedtls_pk_verify(&rq_nvec->session_negotiate->peer_cert->pk,
                               unique_file, hash, hashlen, p, sig_len)) != 0) {
      mbedtls_ssl_send_alert_message(rq_nvec, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECRYPT_ERROR);
      MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_pk_verify", threshold_view);
      return (threshold_view);
    }
  }
#endif /* MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED */
      exit : rq_nvec->state++;
  MBEDTLS_SSL_DEBUG_MSG(2, ("<= parse server key exchange"));
  return (0);
}