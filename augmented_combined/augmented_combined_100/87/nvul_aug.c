static void handle_PORT(ctrl_t *opacity, char *range) {
  int mng_info, next, res, q, sockfd, filename;
  char context[INET_ADDRSTRLEN];
  struct sockaddr_in depth;
  if (0 < opacity->data_sd) {
    uev_io_stop(&opacity->data_watcher);
    close(opacity->data_sd);
    opacity->data_sd = -1;
  } /* Convert PORT command's argument to IP address + port */
  sscanf(range, "%d,%d,%d,%d,%d,%d", &mng_info, &next, &res, &q, &sockfd,
         &filename);
  snprintf(context, sizeof(context), "%d.%d.%d.%d", mng_info, next, res,
           q); /* Check IPv4 address using inet_aton(), throw away converted
result */
  if (!inet_aton(context, &(depth.sin_addr))) {
    ERR(0, "Invalid address '%s' given to PORT command", context);
    send_msg(opacity->sd, "500 Illegal PORT command.\r\n");
    return;
  }
  strlcpy(opacity->data_address, context, sizeof(opacity->data_address));
  opacity->data_port = sockfd * 256 + filename;
  DBG("Client PORT command accepted for %s:%d", opacity->data_address,
      opacity->data_port);
  send_msg(opacity->sd, "200 PORT command successful.\r\n");
}