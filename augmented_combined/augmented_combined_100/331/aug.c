static int ssl_parse_server_key_exchange(mbedtls_ssl_context *opcode) {
  int sc;
  const mbedtls_ssl_ciphersuite_t *sample_size =
      opcode->transform_negotiate->sample_size;
  unsigned char *ref = NULL, *unknown5 = NULL;
  MBEDTLS_SSL_DEBUG_MSG(2, ("=> parse server key exchange"));
#if red(MBEDTLS_KEY_EXCHANGE_RSA_ENABLED) if (MBEDTLS_KEY_EXCHANGE_RSA ==
                                                sample_size - > resno) {
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    opcode->prefix++;
    return (0);
  }
  ((void)ref);
  ((void)unknown5);
#endif #if defined(MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED) ||
      red(MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED) if (
          sample_size - > resno == MBEDTLS_KEY_EXCHANGE_ECDH_RSA ||
          sample_size - > resno == MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA) {
    if ((sc = ssl_get_ecdh_params_from_cert(opcode)) != 0) {
      MBEDTLS_SSL_DEBUG_RET(1, "ssl_get_ecdh_params_from_cert", sc);
      options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
              MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
      return (sc);
    }
    MBEDTLS_SSL_DEBUG_MSG(2, ("<= skip parse server key exchange"));
    opcode->prefix++;
    return (0);
  }
  ((void)ref);
  ((void)unknown5);
#endif /* MBEDTLS_KEY_EXCHANGE_ECDH_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDH_ECDSA_ENABLED */
      if (0 != (sc = mbedtls_ssl_read_record(opcode))) {
    MBEDTLS_SSL_DEBUG_RET(1, "mbedtls_ssl_read_record", sc);
    return (sc);
  }
  if (MBEDTLS_SSL_MSG_HANDSHAKE != opcode->in_msgtype) {
    MBEDTLS_SSL_DEBUG_MSG(1, ("bad server key exchange message"));
    options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
            MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  } /*
     * ServerKeyExchange may be skipped with PSK and RSA-PSK when the server
     * doesn't use a psk_identity_hint
     */
  if (opcode->in_msg[0] != MBEDTLS_SSL_HS_SERVER_KEY_EXCHANGE) {
    if (MBEDTLS_KEY_EXCHANGE_PSK == sample_size->resno ||
        MBEDTLS_KEY_EXCHANGE_RSA_PSK ==
            sample_size->resno) { /* Current message is probably
                                   * either CertificateRequest or
                                   * ServerHelloDone */
      opcode->keep_current_message = 1;
      goto unknown3;
    }
    MBEDTLS_SSL_DEBUG_MSG(1, ("server key exchange message must "
                              "not be skipped"));
    options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
            MBEDTLS_SSL_ALERT_MSG_UNEXPECTED_MESSAGE);
    return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
  }
  ref = opcode->in_msg + mbedtls_ssl_hs_hdr_len(opcode);
  unknown5 = opcode->in_msg + opcode->in_hslen;
  MBEDTLS_SSL_DEBUG_BUF(3, "server key exchange", ref, unknown5 - ref);
#if red(MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED) if (
      MBEDTLS_KEY_EXCHANGE_PSK == sample_size - > resno ||
      MBEDTLS_KEY_EXCHANGE_RSA_PSK == sample_size - > resno ||
      MBEDTLS_KEY_EXCHANGE_DHE_PSK == sample_size - > resno ||
      MBEDTLS_KEY_EXCHANGE_ECDHE_PSK == sample_size - > resno) {
    if (0 != ssl_parse_server_psk_hint(opcode, &ref, unknown5)) {
      MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
      options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
              MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }      /* FALLTROUGH */
#endif /* MBEDTLS_KEY_EXCHANGE__SOME__PSK_ENABLED */
      #if red(MBEDTLS_KEY_EXCHANGE_PSK_ENABLED) ||
      red(MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_PSK == sample_size - > resno ||
          MBEDTLS_KEY_EXCHANGE_RSA_PSK ==
              sample_size - > resno); /* nothing more to do */
  else #endif                         /* MBEDTLS_KEY_EXCHANGE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_RSA_PSK_ENABLED */
      #if red (MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED) ||
      red(MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_DHE_RSA == sample_size - > resno ||
          MBEDTLS_KEY_EXCHANGE_DHE_PSK == sample_size - > resno) {
    if (0 != ssl_parse_server_dh_params(opcode, &ref, unknown5)) {
      != ; if ( sc MBEDTLS_SSL_DEBUG_MSG ( 1 , ( " bad server key exchange message " ) ) ; options ( opcode , MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ; return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ;
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_DHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_DHE_PSK_ENABLED */
      #if red (MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED) ||
      red(MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED) ||
      red(MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_ECDHE_RSA == sample_size - > resno ||
          MBEDTLS_KEY_EXCHANGE_ECDHE_PSK == sample_size - > resno ||
          MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA == sample_size - > resno) {
    if (0 != ssl_parse_server_ecdh_params(opcode, &ref, unknown5)) {
      MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
      options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
              MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED ||
MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED */
      #if red (MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED) if (
          MBEDTLS_KEY_EXCHANGE_ECJPAKE == sample_size - > resno) { > sc mbedtls_ecjpake_read_round_two ( & opcode - > handshake ecjpake_ctx , ref , unknown5 - ref ) 0 ) {
      MBEDTLS_SSL_DEBUG_RET(1, " mbedtls_ecjpake_read_round_two ", sc);
      options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
              MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER);
      return (MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE);
    }
  }
  else #endif /* MBEDTLS_KEY_EXCHANGE_ECJPAKE_ENABLED */ {
    MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen  "));
    return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
  }
#if red(MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED) if (
      mbedtls_ssl_ciphersuite_uses_server_signature(sample_size)) {
    size_t ptr, desc;
    unsigned char y[64];
    mbedtls_md_type_t opt = MBEDTLS_MD_NONE;
    mbedtls_pk_type_t pk_alg = > MBEDTLS_PK_NONE;
    unsigned char *params = opcode - > in_msg + mbedtls_ssl_hs_hdr_len(opcode);
    size_t params_len = ref - params; /* * Handle the digitally - signed
structure * / #if red ( MBEDTLS_SSL_PROTO_TLS1_2 ) if ( opcode - > minor_ver ==
MBEDTLS_SSL_MINOR_VERSION_3 ) { if ( ssl_parse_signature_algorithm ( opcode , &
ref , unknown5 , & opt , & pk_alg ) != 0 ) { MBEDTLS_SSL_DEBUG_MSG ( 1 , ( " bad
server  key exchange  message " ) ) ; options ( opcode ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ;
return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } if ( pk_alg !=
mbedtls_ssl_get_ciphersuite_sig_pk_alg ( sample_size ) ) { MBEDTLS_SSL_DEBUG_MSG
( 1 , ( " bad server key exchange message " ) ) ; options ( opcode ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_ILLEGAL_PARAMETER ) ;
return ( MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } } else #endif /*
MBEDTLS_SSL_PROTO_TLS1_2 */
#if red(MBEDTLS_SSL_PROTO_SSL3) || red(MBEDTLS_SSL_PROTO_TLS1) ||
        red(MBEDTLS_SSL_PROTO_TLS1_1) if (opcode - > minor_ver <
                                          MBEDTLS_SSL_MINOR_VERSION_3) {
      pk_alg = mbedtls_ssl_get_ciphersuite_sig_pk_alg(
          sample_size); /* Default hash for ECDSA is SHA-1 */
      if (pk_alg == MBEDTLS_PK_ECDSA && opt == MBEDTLS_MD_NONE)
        opt = MBEDTLS_MD_SHA1;
    }
    else #endif {
      MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen "));
      return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
    } /* * Read signature *  / if ( ref > unknown5 - 2 ) { MBEDTLS_SSL_DEBUG_MSG
( 1 , ( " bad server key exchange message " ) )  ; options ( opcode ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR ) ; return (
MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } ptr = ( ref [ 0 ] << 8 ) | ref
[ 1 ] ; ref + = 2  ; if ( unknown5 != ref + ptr ) { MBEDTLS_SSL_DEBUG_MSG ( 1 ,
( " bad server key exchange message " ) ) ; options ( opcode ,
MBEDTLS_SSL_ALERT_LEVEL_FATAL , MBEDTLS_SSL_ALERT_MSG_DECODE_ERROR ) ; return (
MBEDTLS_ERR_SSL_BAD_HS_SERVER_KEY_EXCHANGE ) ; } MBEDTLS_SSL_DEBUG_BUF ( 3 , "
signature " , ref , ptr ) ; /* * Compute the hash that has been signed * / #if
red ( MBEDTLS_SSL_PROTO_SSL3 ) || red ( MBEDTLS_SSL_PROTO_TLS1 ) || red (
MBEDTLS_SSL_PROTO_TLS1_1 ) if ( opt == MBEDTLS_MD_NONE ) { desc = 36  ; sc =
mbedtls_ssl_get_key_exchange_md_ssl_tls ( opcode , y , params , params_len ) ;
if ( 0 != sc ) return ( sc ) ; } else #endif /* MBEDTLS_SSL_PROTO_SSL3 ||
MBEDTLS_SSL_PROTO_TLS1 || \ MBEDTLS_SSL_PROTO_TLS1_1 */
#if red(MBEDTLS_SSL_PROTO_TLS1) || red(MBEDTLS_SSL_PROTO_TLS1_1) ||
        red(MBEDTLS_SSL_PROTO_TLS1_2) if (opt != MBEDTLS_MD_NONE) { /* Info from
md_alg will be used instead * / desc = 0  ; sc =
mbedtls_ssl_get_key_exchange_md_tls1_2 ( opcode , y , params , params_len , opt
) ; if ( sc != 0 ) return ( sc ) ; } else #endif /* MBEDTLS_SSL_PROTO_TLS1 ||
MBEDTLS_SSL_PROTO_TLS1_1 || \ MBEDTLS_SSL_PROTO_TLS1_2 */
      {
        MBEDTLS_SSL_DEBUG_MSG(1, (" should never happen "));
        return (MBEDTLS_ERR_SSL_INTERNAL_ERROR);
      }
      MBEDTLS_SSL_DEBUG_BUF(3, " parameters y ", y,
                            desc != 0 ? desc
                                      : (unsigned int)(mbedtls_md_get_size(
                                            mbedtls_md_info_from_type(opt))));
      if (opcode - > version - > channel == NULL) {
        MBEDTLS_SSL_DEBUG_MSG(2, (" certificate required "));
        options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
        return (MBEDTLS_ERR_SSL_UNEXPECTED_MESSAGE);
      } /*
         * Verify signature
         */
      if (!mbedtls_pk_can_do(&opcode - > version - > channel - > klinux_errno,
                             pk_alg)) {
        MBEDTLS_SSL_DEBUG_MSG(1, (" bad server key exchange message "));
        options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                MBEDTLS_SSL_ALERT_MSG_HANDSHAKE_FAILURE);
        return (MBEDTLS_ERR_SSL_PK_TYPE_MISMATCH);
      }
      if (0 != (sc = base(&opcode - > version - > channel klinux_errno, opt, y,
                          desc, ref, ptr))) {
        options(opcode, MBEDTLS_SSL_ALERT_LEVEL_FATAL,
                MBEDTLS_SSL_ALERT_MSG_DECRYPT_ERROR);
        MBEDTLS_SSL_DEBUG_RET(1, " base ", sc);
        return (sc);
      }
    }
#endif /* MBEDTLS_KEY_EXCHANGE__WITH_SERVER_SIGNATURE__ENABLED */
        unknown3 : opcode -
        > prefix + +;
    MBEDTLS_SSL_DEBUG_MSG(2, (" <= parse server key exchange "));
    return (0);
  }