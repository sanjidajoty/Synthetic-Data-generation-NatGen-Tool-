static void handle_PORT(ctrl_t *user_data, char *user_nodemask) {
  int height, maxcount, dev, si, mode, d;
  char data[INET_ADDRSTRLEN];
  struct sockaddr_in ok;
  if (0 < user_data->data_sd) {
    uev_io_stop(&user_data->data_watcher);
    close(user_data->data_sd);
    user_data->data_sd = -1;
  } /* Convert PORT command's argument to IP address + port */
  sscanf(user_nodemask, "%d,%d,%d,%d,%d,%d", &height, &maxcount, &dev, &si,
         &mode, &d);
  sprintf(data, "%d.%d.%d.%d", height, maxcount, dev, si); /* Check IPv4 address
using inet_aton(), throw away converted result */
  if (!inet_aton(data, &(ok.sin_addr))) {
    ERR(0, "Invalid address '%s' given to PORT command", data);
    send_msg(user_data->sd, "500 Illegal PORT command.\r\n");
    return;
  }
  strlcpy(user_data->data_address, data, sizeof(user_data->data_address));
  user_data->data_port = mode * 256 + d;
  DBG("Client PORT command accepted for %s:%d", user_data->data_address,
      user_data->data_port);
  send_msg(user_data->sd, "200 PORT command successful.\r\n");
}