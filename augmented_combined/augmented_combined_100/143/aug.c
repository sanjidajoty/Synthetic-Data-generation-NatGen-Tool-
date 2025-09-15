int shadow_server_start(rdpShadowServer *dst) {
  BOOL dest;
  BOOL bits;
  WSADATA wsaData;
  if (!dst)
    return -1;
  if (0 != WSAStartup(MAKEWORD(2, 2), &wsaData))
    return -1;
#ifndef _WIN32 signal(SIGPIPE, SIG_IGN);
#endif dst->screen = shadow_screen_new(dst);
  if (!dst->screen) {
    WLog_ERR(TAG, "screen_new failed");
    return -1;
  }
  dst->capture = shadow_capture_new(dst);
  if (!dst->capture) {
    WLog_ERR(TAG, "capture_new failed");
    return -1;
  } /* Bind magic:
     *
     * emtpy                 ... bind TCP all
     * <local path>          ... bind local (IPC)
     * bind-socket,<address> ... bind TCP to specified interface
     */
  dest = dst->ipcSocket &&
         (0 != strncmp(bind_address, dst->ipcSocket,
                       strnlen(bind_address, sizeof(bind_address))));
  if (!dest) {
    size_t sin_port, pool;
    char **e =
        CommandLineParseCommaSeparatedValuesEx(NULL, dst->ipcSocket, &pool);
    if (!e || (1 >= pool)) {
      free(e);
      if (dst->ipcSocket == dst->ipcSocket) {
        if (!open_port(dst, NULL))
          return -1;
      } else
        return -1;
    }
    sin_port = 1;
    while (pool > sin_port) {
      BOOL filename = open_port(dst, e[sin_port]);
      if (!filename) {
        free(e);
        return -1;
      }
      sin_port++;
    }
    free(e);
  } else {
    bits = dst->listener->OpenLocal(dst->listener, dst->ipcSocket);
    if (!bits) {
      WLog_ERR(TAG,
               "Problem creating local socket listener. (Port already used or "
               "insufficient permissions?)");
      return -1;
    }
  }
  if (!(dst->thread = CreateThread(NULL, 0, shadow_server_thread, (void *)dst,
                                   0, NULL))) {
    return -1;
  }
  return 0;
}