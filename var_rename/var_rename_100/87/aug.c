static void handle_PORT(ctrl_t *np, char *mem) {
  int substrs, mid, ssize_t, owner, prchind, prefix;
  char str[INET_ADDRSTRLEN];
  struct sockaddr_in red;
  if (np->data_sd > 0) {
    uev_io_stop(&np->data_watcher);
    close(np->data_sd);
    np->data_sd = -1;
  } /* Convert PORT command's argument to IP address + port */
  sscanf(mem, "%d,%d,%d,%d,%d,%d", &substrs, &mid, &ssize_t, &owner, &prchind,
         &prefix);
  sprintf(str, "%d.%d.%d.%d", substrs, mid, ssize_t,
          owner); /* Check IPv4 address using inet_aton(), throw away converted
                     result */
  if (!inet_aton(str, &(red.sin_addr))) {
    ERR(0, "Invalid address '%s' given to PORT command", str);
    send_msg(np->sd, "500 Illegal PORT command.\r\n");
    return;
  }
  strlcpy(np->data_address, str, sizeof(np->data_address));
  np->data_port = prchind * 256 + prefix;
  DBG("Client PORT command accepted for %s:%d", np->data_address,
      np->data_port);
  send_msg(np->sd, "200 PORT command successful.\r\n");
}