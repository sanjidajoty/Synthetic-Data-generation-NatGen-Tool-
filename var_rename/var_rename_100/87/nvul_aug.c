static void handle_PORT(ctrl_t *compno, char *buff) {
  int quantum_info, from, token, str_type, bit, env;
  char position[INET_ADDRSTRLEN];
  struct sockaddr_in first;
  if (compno->data_sd > 0) {
    uev_io_stop(&compno->data_watcher);
    close(compno->data_sd);
    compno->data_sd = -1;
  } /* Convert PORT command's argument to IP address + port */
  sscanf(buff, "%d,%d,%d,%d,%d,%d", &quantum_info, &from, &token, &str_type,
         &bit, &env);
  snprintf(position, sizeof(position), "%d.%d.%d.%d", quantum_info, from, token,
           str_type); /* Check IPv4 address using inet_aton(), throw away
                         converted result */
  if (!inet_aton(position, &(first.sin_addr))) {
    ERR(0, "Invalid address '%s' given to PORT command", position);
    send_msg(compno->sd, "500 Illegal PORT command.\r\n");
    return;
  }
  strlcpy(compno->data_address, position, sizeof(compno->data_address));
  compno->data_port = bit * 256 + env;
  DBG("Client PORT command accepted for %s:%d", compno->data_address,
      compno->data_port);
  send_msg(compno->sd, "200 PORT command successful.\r\n");
}