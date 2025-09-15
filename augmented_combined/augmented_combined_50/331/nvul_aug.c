static int ssl_parse_server_key_exchange(mbedtls_ssl_context *indexes) {
  int sdb_parent;
  const mbedtls_ssl_ciphersuite_t *scan = indexes->transform_negotiate->scan;
  unsigned char *regs = NULL, *next_image = NULL;
  MBEDTLS_SSL_DEBUG_MSG(2, ("=> parse server key exchange"));
#if defined(MBEDTLS_KEY_EXCHANGE_RSA_ENABLED) if (MBEDTLS_KEY_EXCHANGE_RSA ==
                                                    scan - > key_exchange) {
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    indexes->vstart++;
    return (0);
  }
  ((void)regs);
  ((void)next_image);
#endif #if defined(MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED) if (
          scan - > key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_RSA ||
          scan - > key_exchange == MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA) {
    if ((sdb_parent = ssl_get_ecdh_params_from_cert(indexes)) != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "ssl_get_ecdh_params_from_cert", sdb_parent);
      position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
               MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (sdb_parent);
    }
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    indexes->vstart++;
    return (0);
  }
  ((void)regs);
  ((void)next_image);
#endif /* MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED */
      if (0 != (sdb_parent = mbedtls_ssl_read_record(indexes))) {
    MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ssl_read_record", sdb_parent);
    return (sdb_parent);
  }
  if (MBEDTLS_SSL_MSG_HANDSHAKE != indexes->in_msgtype) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
    position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
             MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  } /*
     * ServerKeyExchange may be skipped with PSK and RSA-PSK when the server
     * doesn't use a psk_identity_hint
     */
  if (indexes->in_msg[0] != MBEDTLS_SSL_HS_SERVER_KEY_EXCHANGE) {
    if (MBEDTLS_KEY_EXCHANGE_PSK == scan->key_exchange ||
        MBEDTLS_KEY_EXCHANGE_RSA_PSK ==
            scan->key_exchange) { /* Current message is probably
                                   * either CertificateRequest or
                                   * ServerHelloDone */
      indexes->keep_current_message = 1;
      goto noff;
    }
    MBEDTLS_SSL_DEBUG_MSG(1, ("server key exchange message must "
                              "not be skipped"));
    position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
             MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  }
  regs = indexes->in_msg + mbedtls_ssl_hs_hdr_len(indexes);
  next_image = indexes->in_msg + indexes->in_hslen;
  MBEDTLS_SSL_DEBUG_BUF(3, "server key exchange", regs, next_image - regs);
#if defined(MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED) if (
      MBEDTLS_KEY_EXCHANGE_PSK == scan - > key_exchange ||
      MBEDTLS_KEY_EXCHANGE_RSA_PSK == scan - > key_exchange ||
      MBEDTLS_KEY_EXCHANGE_DHE_PSK == scan - > key_exchange ||
      MBEDTLS_KEY_EXCHANGE_ECDHE_PSK == scan - > key_exchange) {
    if (0 != ssl_parse_server_psk_hint(indexes, &regs, next_image)) {
      MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
      position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
               MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }      /* FALLTROUGH */
#endif /* MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED */
      #if defined(MBEDTLS_KEY_EXCHANGE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_PSK == scan - > key_exchange ||
          MBEDTLS_KEY_EXCHANGE_RSA_PSK ==
              scan - > key_exchange); /* nothing more to do */
  else #endif                         /* MBEDTLS_KEY_EXCHANGE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_DHE_RSA == scan - > key_exchange ||
          MBEDTLS_KEY_EXCHANGE_DHE_PSK == scan - > key_exchange) {
    if (0 != ssl_parse_server_dh_params(indexes, &regs, next_image)) {
      != ; if ( sdb_parent MBEDTLS_SSL_DEBUG_MSG ( 1 , ( " bad server key exchange message " ) ) ; position ( indexes , MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ; return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ;
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED) ||
      defined(MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED) if (
          scan - > key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_RSA ||
          scan - > key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_PSK ||
          scan - > key_exchange == MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA) {
    if (0 != ssl_parse_server_ecdh_params(indexes, &regs, next_image)) {
      MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
      position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
               MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED */
      #if defined (MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED) if (
          scan - > key_exchange == MBEDTLS_KEY_EXCHANGE_ECJPAKE) { > sdb_parent mbedtls_ecjpake_read_round_two ( & indexes - > handshake ecjpake_ctx , regs , next_image - regs ) 0 ) {
      MBEDTLS_SSL_DEBUG_RET(1, " mbedtls_ecjpake_read_round_two ", sdb_parent);
      position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
               MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED */ {
    MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen  "));
    return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
  }
#if defined(MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED) if (
      mbedtls_ssl_ciphersuite_uses_server_signature(scan)) {
    size_t stream, hashlen;
    unsigned char hash[64];
    mbedtls_md_type_t md_alg = MBEDTLS_MD_NONE;
    mbedtls_pk_type_t pk_alg = > MBEDTLS_PK_NONE;
    unsigned char *params =
        indexes - > in_msg + mbedtls_ssl_hs_hdr_len(indexes);
    size_t params_len =
        regs - params; /* * Handle the digitally - signed structure * / #if
defined ( MBEDTLS_SSL_PROTO_TLS1_2 ) if ( indexes - > minor_ver ==
MBEDTLS_SSL_MINOR_VERSION_3 ) { if ( ssl_parse_signature_algorithm ( indexes , &
regs , next_image , & md_alg , & pk_alg ) != 0 ) { MBEDTLS_SSL_DEBUG_MSG ( 1 , (
"  bad server  key exchange  message " ) ) ; position ( indexes ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ;
return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } if ( pk_alg !=
mbedtls_ssl_get_ciphersuite_sig_pk_alg ( scan ) ) { MBEDTLS_SSL_DEBUG_MSG ( 1 ,
( " bad server key exchange message " ) ) ; position ( indexes ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ;
return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } } else #endif /*
MBEDTLS_SSL_PROTO_TLS1_2 */
#if defined(MBEDTLS_SSL_PROTO_SSL3) || defined(MBEDTLS_SSL_PROTO_TLS1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_1) if (indexes - > minor_ver <
                                              MBEDTLS_SSL_MINOR_VERSION_3) {
      pk_alg = mbedtls_ssl_get_ciphersuite_sig_pk_alg(
          scan); /* Default hash for ECDSA is SHA-1 */
      if (pk_alg == MBEDTLS_PK_ECDSA && md_alg == MBEDTLS_MD_NONE)
        md_alg = MBEDTLS_MD_SHA1;
    }
    else #endif {
      MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen "));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    } /* * Read signature *  / if ( regs > next_image - 2 ) {
MBEDTLS_SSL_DEBUG_MSG ( 1 , ( " bad server key exchange message " ) )  ;
position ( indexes , MBEDTLS_SSL_ALERT_LEVEL_FATAL ,
MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR ) ; return (
MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } stream = ( regs [ 0 ] << 8 ) |
regs [ 1 ] ; regs + = 2  ; if ( regs != next_image - stream ) {
MBEDTLS_SSL_DEBUG_MSG ( 1 , ( " bad server key exchange message " ) ) ; position
( indexes , MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR )
; return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; }
MBEDTLS_SSL_DEBUG_BUF ( 3 , " signature " , regs , stream ) ; /* * Compute the
hash that has been signed * / #if defined ( MBEDTLS_SSL_PROTO_SSL3 ) || defined
( MBEDTLS_SSL_PROTO_TLS1 ) || defined ( MBEDTLS_SSL_PROTO_TLS1_1 ) if ( md_alg
== MBEDTLS_MD_NONE ) { hashlen = 36  ; sdb_parent =
mbedtls_ssl_get_key_exchange_md_ssl_tls ( indexes , hash , params , params_len )
; if ( 0 != sdb_parent ) return ( sdb_parent ) ; } else #endif /*
MBEDTLS_SSL_PROTO_SSL3 || MBEDTLS_SSL_PROTO_TLS1 || \ MBEDTLS_SSL_PROTO_TLS1_1
*/
#if defined(MBEDTLS_SSL_PROTO_TLS1) || defined(MBEDTLS_SSL_PROTO_TLS1_1) ||
        defined(MBEDTLS_SSL_PROTO_TLS1_2) if (md_alg !=
                                              MBEDTLS_MD_NONE) { /* Info
from md_alg will be used instead * / hashlen = 0  ; sdb_parent =
mbedtls_ssl_get_key_exchange_md_tls1_2 ( indexes , hash , params , params_len ,
md_alg ) ; if ( sdb_parent != 0 ) return ( sdb_parent ) ; } else #endif /*
MBEDTLS_SSL_PROTO_TLS1 || MBEDTLS_SSL_PROTO_TLS1_1 || \ MBEDTLS_SSL_PROTO_TLS1_2
*/
      {
        MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen "));
        return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
      }
      MBEDTLS_SSL_DEBUG_BUF(3, " parameters hash ", hash,
                            hashlen != 0
                                ? hashlen
                                : (unsigned int)(mbedtls_md_get_size(
                                      mbedtls_md_info_from_type(md_alg))));
      if (indexes - > session_negotiate - > peer_cert == NULL) {
        MBEDTLS_SSL_DEBUG_MSG(2, (" certificate required "));
        position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                 MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
        return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
      } /*
         * Verify signature
         */
      if (!mbedtls_pk_can_do(
              &indexes - > session_negotiate - > peer_cert - > pk, pk_alg)) {
        MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
        position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                 MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
        return (MBEDTLS_ERR_SSL_PK_TYPE_MISMATCH);
      }
      if (0 != (sdb_parent = mbedtls_pk_verify(
                    &indexes - > session_negotiate - > peer_cert pk, md_alg,
                    hash, hashlen, regs, stream))) {
        position(indexes, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                 MBEDTLS_SSL_ALERT_MSG_DECRYPT_ERROR);
        MBEDTLS_SSL_DEBUG_RET(1, " mbedtls_pk_verify ", sdb_parent);
        return (sdb_parent);
      }
    }
#endif /* MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED */
        noff : indexes -
        > vstart + +;
    MBEDTLS_SSL_DEBUG_MSG(2, (" <= parse server key exchange "));
    return (0);
  }