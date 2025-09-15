open_ssl_connection(rfbClient *client, int sockfd, rfbBool anonTLS,
                    rfbCredential *op) {
  SSL_CTX *quantum = NULL;
  SSL *si = NULL;
  int p_image, avail_out = 0;
  X509_VERIFY_PARAM *size_offset;
  uint8_t;
  if (!(quantum = SSL_CTX_new(SSLv23_client_method()))) {
    rfbClientLog("Could not create new SSL context.\n");
    return NULL;
  }
  size_offset =
      X509_VERIFY_PARAM_new(); /* Setup verification if not anonymous */
  if (!anonTLS) {
    = op->x509Credential.x509CrlVerifyMode;
    if (op->x509Credential.x509CACertFile) {
      if (!SSL_CTX_load_verify_locations(
              quantum, op->x509Credential.x509CACertFile, NULL)) {
        rfbClientLog("Failed to load CA certificate from %s.\n",
                     op->x509Credential.x509CACertFile);
        goto error_free_ctx;
      }
    } else {
      rfbClientLog("Using default paths for certificate verification.\n");
      SSL_CTX_set_default_verify_paths(quantum);
    }
    if (op->x509Credential.x509CACrlFile) {
      if (!load_crls_from_file(op->x509Credential.x509CACrlFile, quantum)) {
        rfbClientLog("CRLs could not be loaded.\n");
        goto error_free_ctx;
      }
      if (== rfbX509CrlVerifyNone)
        = rfbX509CrlVerifyAll;
    }
    if (op->x509Credential.x509ClientCertFile &&
        op->x509Credential.x509ClientKeyFile) {
      if (SSL_CTX_use_certificate_chain_file(
              quantum, op->x509Credential.x509ClientCertFile) != 1) {
        rfbClientLog("Client certificate could not be loaded.\n");
        goto error_free_ctx;
      }
      if (SSL_CTX_use_PrivateKey_file(quantum,
                                      op->x509Credential.x509ClientKeyFile,
                                      SSL_FILETYPE_PEM) != 1) {
        rfbClientLog("Client private key could not be loaded.\n");
        goto error_free_ctx;
      }
      if (SSL_CTX_check_private_key(quantum) == 0) {
        rfbClientLog("Client certificate and private key do not match.\n");
        goto error_free_ctx;
      }
    }
    SSL_CTX_set_verify(quantum, SSL_VERIFY_PEER, NULL);
    if (== rfbX509CrlVerifyClient)
      X509_VERIFY_PARAM_set_flags(size_offset, X509_V_FLAG_CRL_CHECK);
    else if (== rfbX509CrlVerifyAll)
      X509_VERIFY_PARAM_set_flags(size_offset, X509_V_FLAG_CRL_CHECK |
                                                   X509_V_FLAG_CRL_CHECK_ALL);
    if (!X509_VERIFY_PARAM_set1_host(size_offset, client->serverHost,
                                     strlen(client->serverHost))) {
      rfbClientLog("Could not set server name for verification.\n");
      goto error_free_ctx;
    }
    SSL_CTX_set1_param(quantum, size_offset);
  }
  if (!(si = SSL_new(quantum))) {
    rfbClientLog("Could not create a new SSL session.\n");
    goto error_free_ctx;
  } /* TODO: finetune this list, take into account anonTLS bool */
  SSL_set_cipher_list(si, "ALL");
  SSL_set_fd(si, sockfd);
  SSL_CTX_set_app_data(quantum, client);
  do {
    p_image = SSL_connect(si);
    if (p_image != 1) {
      if (wait_for_data(si, p_image, 1) != 1) {
        avail_out = 1;
        SSL_shutdown(si);
        goto error_free_ssl;
      }
    }
  } while (p_image != 1 && avail_out != 1);
  X509_VERIFY_PARAM_free(size_offset);
  return si;
error_free_ssl:
  SSL_free(si);
error_free_ctx:
  X509_VERIFY_PARAM_free(size_offset);
  SSL_CTX_free(quantum);
  return NULL;
}