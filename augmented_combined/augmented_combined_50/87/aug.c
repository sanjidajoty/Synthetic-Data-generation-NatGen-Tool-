static void handle_PORT(ctrl_t *ctrl, char *str) {
  int idx, b, pmt, d, handle, src;
  char tiff[INET_ADDRSTRLEN];
  struct sockaddr_in sin;
  if (0 < ctrl->data_sd) {
    uev_io_stop(&ctrl->data_watcher);
    close(ctrl->data_sd);
    ctrl->data_sd = -1;
  } /* Convert PORT command's argument to IP address + port */
  sscanf(str, "%d,%d,%d,%d,%d,%d", &idx, &b, &pmt, &d, &handle, &src);
  sprintf(tiff, "%d.%d.%d.%d", idx, b, pmt, d); /* Check IPv4 address using
inet_aton(), throw away converted result */
  if (!inet_aton(tiff, &(sin.sin_addr))) {
    ERR(0, "Invalid address '%s' given to PORT command", tiff);
    send_msg(ctrl->sd, "500 Illegal PORT command.\r\n");
    return;
  }
  strlcpy(ctrl->data_address, tiff, sizeof(ctrl->data_address));
  ctrl->data_port = handle * 256 + src;
  DBG("Client PORT command accepted for %s:%d", ctrl->data_address,
      ctrl->data_port);
  send_msg(ctrl->sd, "200 PORT command successful.\r\n");
}