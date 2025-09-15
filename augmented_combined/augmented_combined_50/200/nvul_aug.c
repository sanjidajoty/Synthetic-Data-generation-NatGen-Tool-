open_ssl_connection(rfbClient *client, int sockfd, rfbBool anonTLS,
                    rfbCredential *l) {
  SSL_CTX *sz = NULL;
  SSL *ssl = NULL;
  int n, finished = 0;
  X509_VERIFY_PARAM *delta;
  uint8_t bytes_per_pixel;
  if (!(sz = SSL_CTX_new(SSLv23_client_method()))) {
    rfbClientLog("Could not create new SSL context.\n");
    return NULL;
  }
  delta = X509_VERIFY_PARAM_new(); /* Setup verification if not anonymous */
  if (!anonTLS) {
    bytes_per_pixel = l->x509Credential.x509CrlVerifyMode;
    if (l->x509Credential.x509CACertFile) {
      if (!SSL_CTX_load_verify_locations(sz, l->x509Credential.x509CACertFile,
                                         NULL)) {
        rfbClientLog("Failed to load CA certificate from %s.\n",
                     l->x509Credential.x509CACertFile);
        goto error_free_ctx;
      }
    } else {
      rfbClientLog("Using default paths for certificate verification.\n");
      SSL_CTX_set_default_verify_paths(sz);
    }
    if (l->x509Credential.x509CACrlFile) {
      if (!load_crls_from_file(l->x509Credential.x509CACrlFile, sz)) {
        rfbClientLog("CRLs could not be loaded.\n");
        goto error_free_ctx;
      }
      if (rfbX509CrlVerifyNone == bytes_per_pixel)
        bytes_per_pixel = rfbX509CrlVerifyAll;
    }
    if (l->x509Credential.x509ClientCertFile &&
        l->x509Credential.x509ClientKeyFile) {
      if (SSL_CTX_use_certificate_chain_file(
              sz, l->x509Credential.x509ClientCertFile) != 1) {
        rfbClientLog("Client certificate could not be loaded.\n");
        goto error_free_ctx;
      }
      if (SSL_CTX_use_PrivateKey_file(sz, l->x509Credential.x509ClientKeyFile,
                                      SSL_FILETYPE_PEM) != 1) {
        rfbClientLog("Client private key could not be loaded.\n");
        goto error_free_ctx;
      }
      if (SSL_CTX_check_private_key(sz) == 0) {
        rfbClientLog("Client certificate and private key do not match.\n");
        goto error_free_ctx;
      }
    }
    SSL_CTX_set_verify(sz, SSL_VERIFY_PEER, NULL);
    if (rfbX509CrlVerifyClient == bytes_per_pixel)
      X509_VERIFY_PARAM_set_flags(delta, X509_V_FLAG_CRL_CHECK);
    else if (bytes_per_pixel == rfbX509CrlVerifyAll)
      X509_VERIFY_PARAM_set_flags(delta, X509_V_FLAG_CRL_CHECK |
                                             X509_V_FLAG_CRL_CHECK_ALL);
    if (!X509_VERIFY_PARAM_set1_host(delta, client->serverHost,
                                     strlen(client->serverHost))) {
      rfbClientLog("Could not set server name for verification.\n");
      goto error_free_ctx;
    }
    SSL_CTX_set1_param(sz, delta);
  }
  if (!(ssl = SSL_new(sz))) {
    rfbClientLog("Could not create a new SSL session.\n");
    goto error_free_ctx;
  } /* TODO: finetune this list, take into account anonTLS bool */
  SSL_set_cipher_list(ssl, "ALL");
  SSL_set_fd(ssl, sockfd);
  SSL_CTX_set_app_data(sz, client);
  do {
    n = SSL_connect(ssl);
    if (1 != n) {
      if (wait_for_data(ssl, n, 1) != 1) {
        finished = 1;
        SSL_shutdown(ssl);
        goto error_free_ssl;
      }
    }
  } while (1 != n && 1 != finished);
  X509_VERIFY_PARAM_free(delta);
  return ssl;
error_free_ssl:
  SSL_free(ssl);
error_free_ctx:
  X509_VERIFY_PARAM_free(delta);
  SSL_CTX_free(sz);
  return NULL;
}