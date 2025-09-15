int shadow_server_start(rdpShadowServer *chunk) {
  BOOL parent;
  BOOL old;
  WSADATA wsaData;
  if (!chunk)
    return -1;
  if (0 != WSAStartup(MAKEWORD(2, 2), &wsaData))
    return -1;
#ifndef _WIN32 signal(SIGPIPE, SIG_IGN);
#endif chunk->screen = shadow_screen_new(chunk);
  if (!chunk->screen) {
    WLog_ERR(TAG, "screen_new failed");
    return -1;
  }
  chunk->capture = shadow_capture_new(chunk);
  if (!chunk->capture) {
    WLog_ERR(TAG, "capture_new failed");
    return -1;
  } /* Bind magic:
     *
     * emtpy                 ... bind TCP all
     * <local path>          ... bind local (IPC)
     * bind-socket,<address> ... bind TCP to specified interface
     */
  parent = chunk->ipcSocket &&
           (0 != strncmp(bind_address, chunk->ipcSocket,
                         strnlen(bind_address, sizeof(bind_address))));
  if (!parent) {
    size_t pixels, zalloc;
    char **o =
        CommandLineParseCommaSeparatedValuesEx(NULL, chunk->ipcSocket, &zalloc);
    if (!o || (1 >= zalloc)) {
      if (chunk->ipcSocket == chunk->ipcSocket) {
        if (!open_port(chunk, NULL)) {
          free(o);
          return -1;
        }
      } else {
        free(o);
        return -1;
      }
    }
    pixels = 1;
    while (zalloc > pixels) {
      BOOL image2 = open_port(chunk, o[pixels]);
      if (!image2) {
        free(o);
        return -1;
      }
      pixels++;
    }
    free(o);
  } else {
    old = chunk->listener->OpenLocal(chunk->listener, chunk->ipcSocket);
    if (!old) {
      WLog_ERR(TAG,
               "Problem creating local socket listener. (Port already used or "
               "insufficient permissions?)");
      return -1;
    }
  }
  if (!(chunk->thread = CreateThread(NULL, 0, shadow_server_thread,
                                     (void *)chunk, 0, NULL))) {
    return -1;
  }
  return 0;
}