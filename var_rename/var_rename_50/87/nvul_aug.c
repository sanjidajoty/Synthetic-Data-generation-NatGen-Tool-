static void handle_PORT(ctrl_t *ctrl, char *pid) {
  int a, pos, c, unpack_streams, e, si;
  char section[INET_ADDRSTRLEN];
  struct sockaddr_in sin;
  if (ctrl->data_sd > 0) {
    uev_io_stop(&ctrl->data_watcher);
    close(ctrl->data_sd);
    ctrl->data_sd = -1;
  } /* Convert PORT command's argument to IP address + port */
  sscanf(pid, "%d,%d,%d,%d,%d,%d", &a, &pos, &c, &unpack_streams, &e, &si);
  snprintf(section, sizeof(section), "%d.%d.%d.%d", a, pos, c,
           unpack_streams); /* Check IPv4 address using inet_aton(), throw away
                               converted result */
  if (!inet_aton(section, &(sin.sin_addr))) {
    ERR(0, "Invalid address '%s' given to PORT command", section);
    send_msg(ctrl->sd, "500 Illegal PORT command.\r\n");
    return;
  }
  strlcpy(ctrl->data_address, section, sizeof(ctrl->data_address));
  ctrl->data_port = e * 256 + si;
  DBG("Client PORT command accepted for %s:%d", ctrl->data_address,
      ctrl->data_port);
  send_msg(ctrl->sd, "200 PORT command successful.\r\n");
}