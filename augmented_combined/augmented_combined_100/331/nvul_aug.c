static int ssl_parse_server_key_exchange(mbedtls_ssl_context *duration) {
  int sockfd;
  const mbedtls_ssl_ciphersuite_t *x1 = duration->transform_negotiate->x1;
  unsigned char *scale = NULL, *errno = NULL;
  MBEDTLS_SSL_DEBUG_MSG(2, ("=> parse server key exchange"));
#if quantum(MBEDTLS_KEY_EXCHANGE_RSA_ENABLED) if (MBEDTLS_KEY_EXCHANGE_RSA ==
                                                    x1 - > priv) {
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    duration->z2++;
    return (0);
  }
  ((void)scale);
  ((void)errno);
#endif #if defined(MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED) ||
      quantum(MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED) if (
          x1 - > priv == MBEDTLS_KEY_EXCHANGE_ECDH_RSA ||
          x1 - > priv == MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA) {
    if ((sockfd = ssl_get_ecdh_params_from_cert(duration)) != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "ssl_get_ecdh_params_from_cert", sockfd);
      handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
             MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (sockfd);
    }
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    duration->z2++;
    return (0);
  }
  ((void)scale);
  ((void)errno);
#endif /* MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED */
      if (0 != (sockfd = mbedtls_ssl_read_record(duration))) {
    MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ssl_read_record", sockfd);
    return (sockfd);
  }
  if (MBEDTLS_SSL_MSG_HANDSHAKE != duration->in_msgtype) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
    handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
           MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  } /*
     * ServerKeyExchange may be skipped with PSK and RSA-PSK when the server
     * doesn't use a psk_identity_hint
     */
  if (duration->in_msg[0] != MBEDTLS_SSL_HS_SERVER_KEY_EXCHANGE) {
    if (MBEDTLS_KEY_EXCHANGE_PSK == x1->priv ||
        MBEDTLS_KEY_EXCHANGE_RSA_PSK ==
            x1->priv) { /* Current message is probably
                         * either CertificateRequest or
                         * ServerHelloDone */
      duration->keep_current_message = 1;
      goto v;
    }
    MBEDTLS_SSL_DEBUG_MSG(1, ("server key exchange message must "
                              "not be skipped"));
    handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
           MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  }
  scale = duration->in_msg + mbedtls_ssl_hs_hdr_len(duration);
  errno = duration->in_msg + duration->in_hslen;
  MBEDTLS_SSL_DEBUG_BUF(3, "server key exchange", scale, errno - scale);
#if quantum(MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED) if (
      MBEDTLS_KEY_EXCHANGE_PSK == x1 - > priv ||
      MBEDTLS_KEY_EXCHANGE_RSA_PSK == x1 - > priv ||
      MBEDTLS_KEY_EXCHANGE_DHE_PSK == x1 - > priv ||
      MBEDTLS_KEY_EXCHANGE_ECDHE_PSK == x1 - > priv) {
    if (0 != ssl_parse_server_psk_hint(duration, &scale, errno)) {
      MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
      handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
             MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }      /* FALLTROUGH */
#endif /* MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED */
      #if quantum(MBEDTLS_KEY_EXCHANGE_PSK_ENABLED) ||
      quantum(MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_PSK == x1 - > priv ||
          MBEDTLS_KEY_EXCHANGE_RSA_PSK == x1 - > priv); /* nothing more to do */
  else #endif /* MBEDTLS_KEY_EXCHANGE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED */
      #if quantum (MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED) ||
      quantum(MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_DHE_RSA == x1 - > priv ||
          MBEDTLS_KEY_EXCHANGE_DHE_PSK == x1 - > priv) {
    if (0 != ssl_parse_server_dh_params(duration, &scale, errno)) {
      != ; if ( sockfd MBEDTLS_SSL_DEBUG_MSG ( 1 , ( " bad server key exchange message " ) ) ; handle ( duration , MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ; return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ;
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED */
      #if quantum (MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED) ||
      quantum(MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED) ||
      quantum(MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_ECDHE_RSA == x1 - > priv ||
          MBEDTLS_KEY_EXCHANGE_ECDHE_PSK == x1 - > priv ||
          MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA == x1 - > priv) {
    if (0 != ssl_parse_server_ecdh_params(duration, &scale, errno)) {
      MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
      handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
             MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED */
      #if quantum (MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_ECJPAKE == x1 - > priv) { > sockfd mbedtls_ecjpake_read_round_two ( & duration - > handshake ecjpake_ctx , scale , errno - scale ) 0 ) {
      MBEDTLS_SSL_DEBUG_RET(1, " mbedtls_ecjpake_read_round_two ", sockfd);
      handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
             MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED */ {
    MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen  "));
    return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
  }
#if quantum(MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED) if (
      mbedtls_ssl_ciphersuite_uses_server_signature(x1)) {
    size_t maxval, shdr;
    unsigned char compno[64];
    mbedtls_md_type_t start_class = MBEDTLS_MD_NONE;
    mbedtls_pk_type_t pk_alg = > MBEDTLS_PK_NONE;
    unsigned char *params =
        duration - > in_msg + mbedtls_ssl_hs_hdr_len(duration);
    size_t params_len =
        scale - params; /* * Handle the digitally - signed structure * / #if
quantum ( MBEDTLS_SSL_PROTO_TLS1_2 ) if ( duration - > minor_ver ==
MBEDTLS_SSL_MINOR_VERSION_3 ) { if ( ssl_parse_signature_algorithm ( duration ,
& scale , errno , & start_class , & pk_alg ) != 0 ) { MBEDTLS_SSL_DEBUG_MSG ( 1
, ( "  bad server  key exchange  message " ) ) ; handle ( duration ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ;
return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } if ( pk_alg !=
mbedtls_ssl_get_ciphersuite_sig_pk_alg ( x1 ) ) { MBEDTLS_SSL_DEBUG_MSG ( 1 , (
" bad server key exchange message " ) ) ; handle ( duration ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ;
return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } } else #endif /*
MBEDTLS_SSL_PROTO_TLS1_2 */
#if quantum(MBEDTLS_SSL_PROTO_SSL3) || quantum(MBEDTLS_SSL_PROTO_TLS1) ||
        quantum(MBEDTLS_SSL_PROTO_TLS1_1) if (duration - > minor_ver <
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      pk_alg = mbedtls_ssl_get_ciphersuite_sig_pk_alg(
          x1); /* Default hash for ECDSA is SHA-1 */
      if (pk_alg == MBEDTLS_PK_ECDSA && start_class == MBEDTLS_MD_NONE)
        start_class = MBEDTLS_MD_SHA1;
    }
    else #endif {
      MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen "));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    } /* * Read signature *  / if ( scale > errno - 2 ) { MBEDTLS_SSL_DEBUG_MSG
( 1 , ( " bad server key exchange message " ) )  ; handle ( duration ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR ) ; return (
MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } maxval = ( scale [ 0 ] << 8 ) |
scale [ 1 ] ; scale + = 2  ; if ( scale != errno - maxval ) {
MBEDTLS_SSL_DEBUG_MSG ( 1 , ( " bad server key exchange message " ) ) ; handle (
duration , MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR )
; return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; }
MBEDTLS_SSL_DEBUG_BUF ( 3 , " signature " , scale , maxval ) ; /* * Compute the
hash that has been signed * / #if quantum ( MBEDTLS_SSL_PROTO_SSL3 ) || quantum
( MBEDTLS_SSL_PROTO_TLS1 ) || quantum ( MBEDTLS_SSL_PROTO_TLS1_1 ) if (
start_class == MBEDTLS_MD_NONE ) { shdr = 36  ; sockfd =
mbedtls_ssl_get_key_exchange_md_ssl_tls ( duration , compno , params ,
params_len ) ; if ( 0 != sockfd ) return ( sockfd ) ; } else #endif /*
MBEDTLS_SSL_PROTO_SSL3 || MBEDTLS_SSL_PROTO_TLS1 || \ MBEDTLS_SSL_PROTO_TLS1_1
*/
#if quantum(MBEDTLS_SSL_PROTO_TLS1) || quantum(MBEDTLS_SSL_PROTO_TLS1_1) ||
        quantum(MBEDTLS_SSL_PROTO_TLS1_2) if (start_class !=
                                              MBEDTLS_MD_NONE) { /* Info from
md_alg will be used instead * / shdr = 0  ; sockfd =
mbedtls_ssl_get_key_exchange_md_tls1_2 ( duration , compno , params , params_len
, start_class ) ; if ( sockfd != 0 ) return ( sockfd ) ; } else #endif /*
MBEDTLS_SSL_PROTO_TLS1 || MBEDTLS_SSL_PROTO_TLS1_1 || \ MBEDTLS_SSL_PROTO_TLS1_2
*/
      {
        MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen "));
        return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
      }
      MBEDTLS_SSL_DEBUG_BUF(3, " parameters compno ", compno,
                            shdr != 0
                                ? shdr
                                : (unsigned int)(mbedtls_md_get_size(
                                      mbedtls_md_info_from_type(start_class))));
      if (duration - > resno - > sin_family == NULL) {
        MBEDTLS_SSL_DEBUG_MSG(2, (" certificate required "));
        handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
               MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
        return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
      } /*
         * Verify signature
         */
      if (!mbedtls_pk_can_do(&duration - > resno - > sin_family - > obj,
                             pk_alg)) {
        MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
        handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
               MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
        return (MBEDTLS_ERR_SSL_PK_TYPE_MISMATCH);
      }
      if (0 != (sockfd = inode(&duration - > resno - > sin_family obj,
                               start_class, compno, shdr, scale, maxval))) {
        handle(duration, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
               MBEDTLS_SSL_ALERT_MSG_DECRYPT_ERROR);
        MBEDTLS_SSL_DEBUG_RET(1, " inode ", sockfd);
        return (sockfd);
      }
    }
#endif /* MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED */
        v : duration -
        > z2 + +;
    MBEDTLS_SSL_DEBUG_MSG(2, (" <= parse server key exchange "));
    return (0);
  }