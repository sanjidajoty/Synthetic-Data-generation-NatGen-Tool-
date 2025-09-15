open_ssl_connection(rfbClient *client, int sockfd, rfbBool anonTLS,
                    rfbCredential *exception) {
  SSL_CTX *ssl_ctx = NULL;
  SSL *mem = NULL;
  int next, col = 0;
  X509_VERIFY_PARAM *param;
  uint8_t verify_crls = exception->x509Credential.x509CrlVerifyMode;
  if (!(ssl_ctx = SSL_CTX_new(SSLv23_client_method()))) {
    rfbClientLog("Could not create new SSL context.\n");
    return NULL;
  }
  param = X509_VERIFY_PARAM_new(); /* Setup verification if not anonymous */
  if (!anonTLS) {
    if (exception->x509Credential.x509CACertFile) {
      if (!SSL_CTX_load_verify_locations(
              ssl_ctx, exception->x509Credential.x509CACertFile, NULL)) {
        rfbClientLog("Failed to load CA certificate from %s.\n",
                     exception->x509Credential.x509CACertFile);
        goto error_free_ctx;
      }
    } else {
      rfbClientLog("Using default paths for certificate verification.\n");
      SSL_CTX_set_default_verify_paths(ssl_ctx);
    }
    if (exception->x509Credential.x509CACrlFile) {
      if (!load_crls_from_file(exception->x509Credential.x509CACrlFile,
                               ssl_ctx)) {
        rfbClientLog("CRLs could not be loaded.\n");
        goto error_free_ctx;
      }
      if (verify_crls == rfbX509CrlVerifyNone)
        verify_crls = rfbX509CrlVerifyAll;
    }
    if (exception->x509Credential.x509ClientCertFile &&
        exception->x509Credential.x509ClientKeyFile) {
      if (SSL_CTX_use_certificate_chain_file(
              ssl_ctx, exception->x509Credential.x509ClientCertFile) != 1) {
        rfbClientLog("Client certificate could not be loaded.\n");
        goto error_free_ctx;
      }
      if (SSL_CTX_use_PrivateKey_file(
              ssl_ctx, exception->x509Credential.x509ClientKeyFile,
              SSL_FILETYPE_PEM) != 1) {
        rfbClientLog("Client private key could not be loaded.\n");
        goto error_free_ctx;
      }
      if (SSL_CTX_check_private_key(ssl_ctx) == 0) {
        rfbClientLog("Client certificate and private key do not match.\n");
        goto error_free_ctx;
      }
    }
    SSL_CTX_set_verify(ssl_ctx, SSL_VERIFY_PEER, NULL);
    if (verify_crls == rfbX509CrlVerifyClient)
      X509_VERIFY_PARAM_set_flags(param, X509_V_FLAG_CRL_CHECK);
    else if (verify_crls == rfbX509CrlVerifyAll)
      X509_VERIFY_PARAM_set_flags(param, X509_V_FLAG_CRL_CHECK |
                                             X509_V_FLAG_CRL_CHECK_ALL);
    if (!X509_VERIFY_PARAM_set1_host(param, client->serverHost,
                                     strlen(client->serverHost))) {
      rfbClientLog("Could not set server name for verification.\n");
      goto error_free_ctx;
    }
    SSL_CTX_set1_param(ssl_ctx, param);
  }
  if (!(mem = SSL_new(ssl_ctx))) {
    rfbClientLog("Could not create a new SSL session.\n");
    goto error_free_ctx;
  } /* TODO: finetune this list, take into account anonTLS bool */
  SSL_set_cipher_list(mem, "ALL");
  SSL_set_fd(mem, sockfd);
  SSL_CTX_set_app_data(ssl_ctx, client);
  do {
    next = SSL_connect(mem);
    if (next != 1) {
      if (wait_for_data(mem, next, 1) != 1) {
        col = 1;
        SSL_shutdown(mem);
        goto error_free_ssl;
      }
    }
  } while (next != 1 && col != 1);
  X509_VERIFY_PARAM_free(param);
  return mem;
error_free_ssl:
  SSL_free(mem);
error_free_ctx:
  X509_VERIFY_PARAM_free(param);
  SSL_CTX_free(ssl_ctx);
  return NULL;
}