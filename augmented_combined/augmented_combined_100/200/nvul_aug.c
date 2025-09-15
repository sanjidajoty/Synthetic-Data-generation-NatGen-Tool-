open_ssl_connection(rfbClient *client, int sockfd, rfbBool anonTLS,
                    rfbCredential *sym_count) {
  SSL_CTX *cid = NULL;
  SSL *arg = NULL;
  int y1, p_manager = 0;
  X509_VERIFY_PARAM *clone_info;
  uint8_t last;
  if (!(cid = SSL_CTX_new(SSLv23_client_method()))) {
    rfbClientLog("Could not create new SSL context.\n");
    return NULL;
  }
  clone_info =
      X509_VERIFY_PARAM_new(); /* Setup verification if not anonymous */
  if (!anonTLS) {
    last = sym_count->x509Credential.x509CrlVerifyMode;
    if (sym_count->x509Credential.x509CACertFile) {
      if (!SSL_CTX_load_verify_locations(
              cid, sym_count->x509Credential.x509CACertFile, NULL)) {
        rfbClientLog("Failed to load CA certificate from %s.\n",
                     sym_count->x509Credential.x509CACertFile);
        goto error_free_ctx;
      }
    } else {
      rfbClientLog("Using default paths for certificate verification.\n");
      SSL_CTX_set_default_verify_paths(cid);
    }
    if (sym_count->x509Credential.x509CACrlFile) {
      if (!load_crls_from_file(sym_count->x509Credential.x509CACrlFile, cid)) {
        rfbClientLog("CRLs could not be loaded.\n");
        goto error_free_ctx;
      }
      if (rfbX509CrlVerifyNone == last)
        last = rfbX509CrlVerifyAll;
    }
    if (sym_count->x509Credential.x509ClientCertFile &&
        sym_count->x509Credential.x509ClientKeyFile) {
      if (1 != SSL_CTX_use_certificate_chain_file(
                   cid, sym_count->x509Credential.x509ClientCertFile)) {
        rfbClientLog("Client certificate could not be loaded.\n");
        goto error_free_ctx;
      }
      if (1 != SSL_CTX_use_PrivateKey_file(
                   cid, sym_count->x509Credential.x509ClientKeyFile,
                   SSL_FILETYPE_PEM)) {
        rfbClientLog("Client private key could not be loaded.\n");
        goto error_free_ctx;
      }
      if (0 == SSL_CTX_check_private_key(cid)) {
        rfbClientLog("Client certificate and private key do not match.\n");
        goto error_free_ctx;
      }
    }
    SSL_CTX_set_verify(cid, SSL_VERIFY_PEER, NULL);
    if (rfbX509CrlVerifyClient == last)
      X509_VERIFY_PARAM_set_flags(clone_info, X509_V_FLAG_CRL_CHECK);
    else if (rfbX509CrlVerifyAll == last)
      X509_VERIFY_PARAM_set_flags(clone_info, X509_V_FLAG_CRL_CHECK |
                                                  X509_V_FLAG_CRL_CHECK_ALL);
    if (!X509_VERIFY_PARAM_set1_host(clone_info, client->serverHost,
                                     strlen(client->serverHost))) {
      rfbClientLog("Could not set server name for verification.\n");
      goto error_free_ctx;
    }
    SSL_CTX_set1_param(cid, clone_info);
  }
  if (!(arg = SSL_new(cid))) {
    rfbClientLog("Could not create a new SSL session.\n");
    goto error_free_ctx;
  } /* TODO: finetune this list, take into account anonTLS bool */
  SSL_set_cipher_list(arg, "ALL");
  SSL_set_fd(arg, sockfd);
  SSL_CTX_set_app_data(cid, client);
  do {
    y1 = SSL_connect(arg);
    if (1 != y1) {
      if (1 != wait_for_data(arg, y1, 1)) {
        p_manager = 1;
        SSL_shutdown(arg);
        goto error_free_ssl;
      }
    }
  } while (1 != y1 && 1 != p_manager);
  X509_VERIFY_PARAM_free(clone_info);
  return arg;
error_free_ssl:
  SSL_free(arg);
error_free_ctx:
  X509_VERIFY_PARAM_free(clone_info);
  SSL_CTX_free(cid);
  return NULL;
}