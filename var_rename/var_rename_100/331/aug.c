static int ssl_parse_server_key_exchange(mbedtls_ssl_context *size) {
  int out_size;
  const mbedtls_ssl_ciphersuite_t *st = size->transform_negotiate->st;
  unsigned char *prog = NULL, *proceed = NULL;
  MBEDTLS_SSL_DEBUG_MSG(2, ("=> parse server key exchange"));
#if defined(MBEDTLS_KEY_EXCHANGE_RSA_ENABLED) if (st->key_exchange ==
                                                    MBEDTLS_KEY_EXCHANGE_RSA) {
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    size->state++;
    return (0);
  }
  ((void)prog);
  ((void)proceed);
#endif #if defined(MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED) if (
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_RSA ||
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA) {
    if ((out_size = ssl_get_ecdh_params_from_cert(size)) != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "ssl_get_ecdh_params_from_cert", out_size);
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (out_size);
    }
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    size->state++;
    return (0);
  }
  ((void)prog);
  ((void)proceed);
#endif /* MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED */
      if ((out_size = mbedtls_ssl_read_record(size)) != 0) {
    MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ssl_read_record", out_size);
    return (out_size);
  }
  if (size->in_msgtype != MBEDTLS_SSL_MSG_HANDSHAKE) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
    mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  } /*
     * ServerKeyExchange may be skipped with PSK and RSA-PSK when the server
     * doesn't use a psk_identity_hint
     */
  if (size->in_msg[0] != MBEDTLS_SSL_HS_SERVER_KEY_EXCHANGE) {
    if (st->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
        st->key_exchange ==
            MBEDTLS_KEY_EXCHANGE_RSA_PSK) { /* Current message is probably
                                             * either CertificateRequest or
                                             * ServerHelloDone */
      size->keep_current_message = 1;
      goto exit;
    }
    MBEDTLS_SSL_DEBUG_MSG(1, ("server key exchange message must "
                              "not be skipped"));
    mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                   MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  }
  prog = size->in_msg + mbedtls_ssl_hs_hdr_len(size);
  proceed = size->in_msg + size->in_hslen;
  MBEDTLS_SSL_DEBUG_BUF(3, "server key exchange", prog, proceed - prog);
#if defined(MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED) if (
      st->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
      st->key_exchange == MBEDTLS_KEY_EXCHANGE_RSA_PSK ||
      st->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_PSK ||
      st->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK) {
    if (ssl_parse_server_psk_hint(size, &prog, proceed) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }      /* FALLTROUGH */
#endif /* MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED */
      #if defined(MBEDTLS_KEY_EXCHANGE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED) if (
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_PSK ||
          st->key_exchange ==
              MBEDTLS_KEY_EXCHANGE_RSA_PSK); /* nothing more to do */
  else #endif /* MBEDTLS_KEY_EXCHANGE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED) if (
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_RSA ||
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_DHE_PSK) {
    if (ssl_parse_server_dh_params(size, &prog, proceed) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED) if (
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_RSA ||
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK ||
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA) {
    if (ssl_parse_server_ecdh_params(size, &prog, proceed) != 0) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED) if (
          st->key_exchange == MBEDTLS_KEY_EXCHANGE_ECJPAKE) {
    out_size = mbedtls_ecjpake_read_round_two(&size->handshake->ecjpake_ctx,
                                              prog, proceed - prog);
    if (out_size != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ecjpake_read_round_two", out_size);
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED */ {
    MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
    return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
  }
#if defined(MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED) if (
      mbedtls_ssl_ciphersuite_uses_server_signature(st)) {
    size_t rv, resno;
    unsigned char property[64];
    mbedtls_md_type_t pair = MBEDTLS_MD_NONE;
    mbedtls_pk_type_t req = MBEDTLS_PK_NONE;
    unsigned char *pages = size->in_msg + mbedtls_ssl_hs_hdr_len(size);
    size_t row = prog - pages; /*
                                * Handle the digitally-signed structure
                                */
#if defined(MBEDTLS_SSL_PROTO_TLS1_2) if (size->minor_ver ==
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      if (ssl_parse_signature_algorithm(size, &prog, proceed, &pair, &req) !=
          0) {
        MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
        mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                       MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
        return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
      }
      if (req != mbedtls_ssl_get_ciphersuite_sig_pk_alg(st)) {
        MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
        mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                       MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
        return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
      }
    }
    else #endif /* MBEDTLS_SSL_PROTO_TLS1_2 */
        #if defined (MBEDTLS_SSL_PROTO_SSL3) ||
        defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (size->minor_ver <
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      req = mbedtls_ssl_get_ciphersuite_sig_pk_alg(
          st); /* Default hash for ECDSA is SHA-1 */
      if (req == MBEDTLS_PK_ECDSA && pair == MBEDTLS_MD_NONE)
        pair = MBEDTLS_MD_SHA1;
    }
    else #endif {
      MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    } /*
       * Read signature
       */
    if (prog > proceed - 2) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
    rv = (prog[0] << 8) | prog[1];
    prog += 2;
    if (proceed != prog + rv) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
    MBEDTLS_SSL_DEBUG_BUF(3, "signature", prog,
                          rv); /*
                                * Compute the hash that has been signed
                                */
#if defined(MBEDTLS_SSL_PROTO_SSL3) || defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (pair == MBEDTLS_MD_NONE) {
      resno = 36;
      out_size =
          mbedtls_ssl_get_key_exchange_md_ssl_tls(size, property, pages, row);
      if (out_size != 0)
        return (out_size);
    }
    else #endif /* MBEDTLS_SSL_PROTO_SSL3 || MBEDTLS_SSL_PROTO_TLS1 || \
MBEDTLS_SSL_PROTO_TLS1_1 */
        #if defined (MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) ||
        defined(
            MBEDTLS_SSL_PROTO_TLS1_2) if (pair !=
                                          MBEDTLS_MD_NONE) { /* Info from md_alg
                                                                will be used
                                                                instead */
      resno = 0;
      out_size = mbedtls_ssl_get_key_exchange_md_tls1_2(size, property, pages,
                                                        row, pair);
      if (out_size != 0)
        return (out_size);
    }
    else #endif /* MBEDTLS_SSL_PROTO_TLS1 || MBEDTLS_SSL_PROTO_TLS1_1 || \
MBEDTLS_SSL_PROTO_TLS1_2 */
    {
      MBEDTLS_SSL_DEBUG_MSG(1, ("should never happen"));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    }
    MBEDTLS_SSL_DEBUG_BUF(3, "parameters hash", property,
                          resno != 0 ? resno
                                     : (unsigned int)(mbedtls_md_get_size(
                                           mbedtls_md_info_from_type(pair))));
    if (size->session_negotiate->peer_cert == NULL) {
      MBEDTLS_SSL_DEBUG_MSG(2, ("certificate required"));
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
    } /*
       * Verify signature
       */
    if (!mbedtls_pk_can_do(&size->session_negotiate->peer_cert->pk, req)) {
      MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (MBEDTLS_ERR_SSL_PK_TYPE_MISMATCH);
    }
    if ((out_size = mbedtls_pk_verify(&size->session_negotiate->peer_cert->pk,
                                      pair, property, resno, prog, rv)) != 0) {
      mbedtls_ssl_send_alert_message(size, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                                     MBEDTLS_SSL_ALERT_MSG_DECRYPT_ERROR);
      MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_pk_verify", out_size);
      return (out_size);
    }
  }
#endif /* MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED */ exit : size
      ->state++;
  MBEDTLS_SSL_DEBUG_MSG(2, ("<= parse server key exchange"));
  return (0);
}