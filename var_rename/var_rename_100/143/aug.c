int shadow_server_start(rdpShadowServer *try0) {
  BOOL id;
  BOOL nc;
  WSADATA wsaData;
  if (!try0)
    return -1;
  if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    return -1;
#ifndef _WIN32 signal(SIGPIPE, SIG_IGN);
#endif try0->screen = shadow_screen_new(try0);
  if (!try0->screen) {
    WLog_ERR(TAG, "screen_new failed");
    return -1;
  }
  try0->capture = shadow_capture_new(try0);
  if (!try0->capture) {
    WLog_ERR(TAG, "capture_new failed");
    return -1;
  } /* Bind magic:
     *
     * emtpy                 ... bind TCP all
     * <local path>          ... bind local (IPC)
     * bind-socket,<address> ... bind TCP to specified interface
     */
  id = try0->ipcSocket &&
       (strncmp(bind_address, try0->ipcSocket,
                strnlen(bind_address, sizeof(bind_address))) != 0);
  if (!id) {
    size_t q, samples_per_pixel;
    char **src = CommandLineParseCommaSeparatedValuesEx(NULL, try0->ipcSocket,
                                                        &samples_per_pixel);
    if (!src || (samples_per_pixel <= 1)) {
      free(src);
      if (try0->ipcSocket == NULL) {
        if (!open_port(try0, NULL))
          return -1;
      } else
        return -1;
    }
    for (q = 1; q < samples_per_pixel; q++) {
      BOOL ssize_t = open_port(try0, src[q]);
      if (!ssize_t) {
        free(src);
        return -1;
      }
    }
    free(src);
  } else {
    nc = try0->listener->OpenLocal(try0->listener, try0->ipcSocket);
    if (!nc) {
      WLog_ERR(TAG,
               "Problem creating local socket listener. (Port already used or "
               "insufficient permissions?)");
      return -1;
    }
  }
  if (!(try0->thread = CreateThread(NULL, 0, shadow_server_thread, (void *)try0,
                                    0, NULL))) {
    return -1;
  }
  return 0;
}