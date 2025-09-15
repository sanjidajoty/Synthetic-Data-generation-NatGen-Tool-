open_ssl_connection(rfbClient *client, int sockfd, rfbBool anonTLS,
                    rfbCredential *module) {
  SSL_CTX *minlen = NULL;
  SSL *text = NULL;
  int row, np = 0;
  X509_VERIFY_PARAM *isum;
  uint8_t found = module->x509Credential.x509CrlVerifyMode;
  if (!(minlen = SSL_CTX_new(SSLv23_client_method()))) {
    rfbClientLog("Could not create new SSL context.\n");
    return NULL;
  }
  isum = X509_VERIFY_PARAM_new(); /* Setup verification if not anonymous */
  if (!anonTLS) {
    if (module->x509Credential.x509CACertFile) {
      if (!SSL_CTX_load_verify_locations(
              minlen, module->x509Credential.x509CACertFile, NULL)) {
        rfbClientLog("Failed to load CA certificate from %s.\n",
                     module->x509Credential.x509CACertFile);
        goto error_free_ctx;
      }
    } else {
      rfbClientLog("Using default paths for certificate verification.\n");
      SSL_CTX_set_default_verify_paths(minlen);
    }
    if (module->x509Credential.x509CACrlFile) {
      if (!load_crls_from_file(module->x509Credential.x509CACrlFile, minlen)) {
        rfbClientLog("CRLs could not be loaded.\n");
        goto error_free_ctx;
      }
      if (rfbX509CrlVerifyNone == found)
        found = rfbX509CrlVerifyAll;
    }
    if (module->x509Credential.x509ClientCertFile &&
        module->x509Credential.x509ClientKeyFile) {
      if (1 != SSL_CTX_use_certificate_chain_file(
                   minlen, module->x509Credential.x509ClientCertFile)) {
        rfbClientLog("Client certificate could not be loaded.\n");
        goto error_free_ctx;
      }
      if (1 != SSL_CTX_use_PrivateKey_file(
                   minlen, module->x509Credential.x509ClientKeyFile,
                   SSL_FILETYPE_PEM)) {
        rfbClientLog("Client private key could not be loaded.\n");
        goto error_free_ctx;
      }
      if (0 == SSL_CTX_check_private_key(minlen)) {
        rfbClientLog("Client certificate and private key do not match.\n");
        goto error_free_ctx;
      }
    }
    SSL_CTX_set_verify(minlen, SSL_VERIFY_PEER, NULL);
    if (rfbX509CrlVerifyClient == found)
      X509_VERIFY_PARAM_set_flags(isum, X509_V_FLAG_CRL_CHECK);
    else if (rfbX509CrlVerifyAll == found)
      X509_VERIFY_PARAM_set_flags(isum, X509_V_FLAG_CRL_CHECK |
                                            X509_V_FLAG_CRL_CHECK_ALL);
    if (!X509_VERIFY_PARAM_set1_host(isum, client->serverHost,
                                     strlen(client->serverHost))) {
      rfbClientLog("Could not set server name for verification.\n");
      goto error_free_ctx;
    }
    SSL_CTX_set1_param(minlen, isum);
  }
  if (!(text = SSL_new(minlen))) {
    rfbClientLog("Could not create a new SSL session.\n");
    goto error_free_ctx;
  } /* TODO: finetune this list, take into account anonTLS bool */
  SSL_set_cipher_list(text, "ALL");
  SSL_set_fd(text, sockfd);
  SSL_CTX_set_app_data(minlen, client);
  do {
    row = SSL_connect(text);
    if (1 != row) {
      if (1 != wait_for_data(text, row, 1)) {
        np = 1;
        SSL_shutdown(text);
        goto error_free_ssl;
      }
    }
  } while (1 != row && 1 != np);
  X509_VERIFY_PARAM_free(isum);
  return text;
error_free_ssl:
  SSL_free(text);
error_free_ctx:
  X509_VERIFY_PARAM_free(isum);
  SSL_CTX_free(minlen);
  return NULL;
}