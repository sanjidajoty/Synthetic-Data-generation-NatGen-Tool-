open_ssl_connection(rfbClient *client, int sockfd, rfbBool anonTLS,
                    rfbCredential *opacity) {
  SSL_CTX *sock = NULL;
  SSL *endian = NULL;
  int quantum_type, plane = 0;
  X509_VERIFY_PARAM *diff;
  uint8_t sc = opacity->x509Credential.x509CrlVerifyMode;
  if (!(sock = SSL_CTX_new(SSLv23_client_method()))) {
    rfbClientLog("Could not create new SSL context.\n");
    return NULL;
  }
  diff = X509_VERIFY_PARAM_new(); /* Setup verification if not anonymous */
  if (!anonTLS) {
    if (opacity->x509Credential.x509CACertFile) {
      if (!SSL_CTX_load_verify_locations(
              sock, opacity->x509Credential.x509CACertFile, NULL)) {
        rfbClientLog("Failed to load CA certificate from %s.\n",
                     opacity->x509Credential.x509CACertFile);
        goto error_free_ctx;
      }
    } else {
      rfbClientLog("Using default paths for certificate verification.\n");
      SSL_CTX_set_default_verify_paths(sock);
    }
    if (opacity->x509Credential.x509CACrlFile) {
      if (!load_crls_from_file(opacity->x509Credential.x509CACrlFile, sock)) {
        rfbClientLog("CRLs could not be loaded.\n");
        goto error_free_ctx;
      }
      if (sc == rfbX509CrlVerifyNone)
        sc = rfbX509CrlVerifyAll;
    }
    if (opacity->x509Credential.x509ClientCertFile &&
        opacity->x509Credential.x509ClientKeyFile) {
      if (SSL_CTX_use_certificate_chain_file(
              sock, opacity->x509Credential.x509ClientCertFile) != 1) {
        rfbClientLog("Client certificate could not be loaded.\n");
        goto error_free_ctx;
      }
      if (SSL_CTX_use_PrivateKey_file(sock,
                                      opacity->x509Credential.x509ClientKeyFile,
                                      SSL_FILETYPE_PEM) != 1) {
        rfbClientLog("Client private key could not be loaded.\n");
        goto error_free_ctx;
      }
      if (SSL_CTX_check_private_key(sock) == 0) {
        rfbClientLog("Client certificate and private key do not match.\n");
        goto error_free_ctx;
      }
    }
    SSL_CTX_set_verify(sock, SSL_VERIFY_PEER, NULL);
    if (sc == rfbX509CrlVerifyClient)
      X509_VERIFY_PARAM_set_flags(diff, X509_V_FLAG_CRL_CHECK);
    else if (sc == rfbX509CrlVerifyAll)
      X509_VERIFY_PARAM_set_flags(diff, X509_V_FLAG_CRL_CHECK |
                                            X509_V_FLAG_CRL_CHECK_ALL);
    if (!X509_VERIFY_PARAM_set1_host(diff, client->serverHost,
                                     strlen(client->serverHost))) {
      rfbClientLog("Could not set server name for verification.\n");
      goto error_free_ctx;
    }
    SSL_CTX_set1_param(sock, diff);
  }
  if (!(endian = SSL_new(sock))) {
    rfbClientLog("Could not create a new SSL session.\n");
    goto error_free_ctx;
  } /* TODO: finetune this list, take into account anonTLS bool */
  SSL_set_cipher_list(endian, "ALL");
  SSL_set_fd(endian, sockfd);
  SSL_CTX_set_app_data(sock, client);
  do {
    quantum_type = SSL_connect(endian);
    if (quantum_type != 1) {
      if (wait_for_data(endian, quantum_type, 1) != 1) {
        plane = 1;
        SSL_shutdown(endian);
        goto error_free_ssl;
      }
    }
  } while (quantum_type != 1 && plane != 1);
  X509_VERIFY_PARAM_free(diff);
  return endian;
error_free_ssl:
  SSL_free(endian);
error_free_ctx:
  X509_VERIFY_PARAM_free(diff);
  SSL_CTX_free(sock);
  return NULL;
}