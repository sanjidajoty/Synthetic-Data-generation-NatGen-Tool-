static void handle_PORT(ctrl_t *ctrl, char *ssl) {
  int num, scale, c, d, e, alpha;
  char zfree[INET_ADDRSTRLEN];
  struct sockaddr_in sin;
  if (0 < ctrl->data_sd) {
    uev_io_stop(&ctrl->data_watcher);
    close(ctrl->data_sd);
    ctrl->data_sd = -1;
  } /* Convert PORT command's argument to IP address + port */
  sscanf(ssl, "%d,%d,%d,%d,%d,%d", &num, &scale, &c, &d, &e, &alpha);
  snprintf(zfree, sizeof(zfree), "%d.%d.%d.%d", num, scale, c, d); /* Check IPv4
address using inet_aton(), throw away converted result */
  if (!inet_aton(zfree, &(sin.sin_addr))) {
    ERR(0, "Invalid address '%s' given to PORT command", zfree);
    send_msg(ctrl->sd, "500 Illegal PORT command.\r\n");
    return;
  }
  strlcpy(ctrl->data_address, zfree, sizeof(ctrl->data_address));
  ctrl->data_port = e * 256 + alpha;
  DBG("Client PORT command accepted for %s:%d", ctrl->data_address,
      ctrl->data_port);
  send_msg(ctrl->sd, "200 PORT command successful.\r\n");
}