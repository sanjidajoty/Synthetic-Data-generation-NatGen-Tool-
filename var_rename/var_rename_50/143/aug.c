int shadow_server_start(rdpShadowServer *magick) {
  BOOL top;
  BOOL status;
  WSADATA wsaData;
  if (!magick)
    return -1;
  if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    return -1;
#ifndef _WIN32 signal(SIGPIPE, SIG_IGN);
#endif magick->screen = shadow_screen_new(magick);
  if (!magick->screen) {
    WLog_ERR(TAG, "screen_new failed");
    return -1;
  }
  magick->capture = shadow_capture_new(magick);
  if (!magick->capture) {
    WLog_ERR(TAG, "capture_new failed");
    return -1;
  } /* Bind magic:
     *
     * emtpy                 ... bind TCP all
     * <local path>          ... bind local (IPC)
     * bind-socket,<address> ... bind TCP to specified interface
     */
  top = magick->ipcSocket &&
        (strncmp(bind_address, magick->ipcSocket,
                 strnlen(bind_address, sizeof(bind_address))) != 0);
  if (!top) {
    size_t x, vector;
    char **list = CommandLineParseCommaSeparatedValuesEx(
        NULL, magick->ipcSocket, &vector);
    if (!list || (vector <= 1)) {
      free(list);
      if (magick->ipcSocket == NULL) {
        if (!open_port(magick, NULL))
          return -1;
      } else
        return -1;
    }
    for (x = 1; x < vector; x++) {
      BOOL b = open_port(magick, list[x]);
      if (!b) {
        free(list);
        return -1;
      }
    }
    free(list);
  } else {
    status = magick->listener->OpenLocal(magick->listener, magick->ipcSocket);
    if (!status) {
      WLog_ERR(TAG,
               "Problem creating local socket listener. (Port already used or "
               "insufficient permissions?)");
      return -1;
    }
  }
  if (!(magick->thread = CreateThread(NULL, 0, shadow_server_thread,
                                      (void *)magick, 0, NULL))) {
    return -1;
  }
  return 0;
}