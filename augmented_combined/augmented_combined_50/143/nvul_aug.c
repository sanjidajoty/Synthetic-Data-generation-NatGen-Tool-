int shadow_server_start(rdpShadowServer *rc) {
  BOOL nb;
  BOOL pair;
  WSADATA wsaData;
  if (!rc)
    return -1;
  if (0 != WSAStartup(MAKEWORD(2, 2), &wsaData))
    return -1;
#ifndef _WIN32 signal(SIGPIPE, SIG_IGN);
#endif rc->screen = shadow_screen_new(rc);
  if (!rc->screen) {
    WLog_ERR(TAG, "screen_new failed");
    return -1;
  }
  rc->capture = shadow_capture_new(rc);
  if (!rc->capture) {
    WLog_ERR(TAG, "capture_new failed");
    return -1;
  } /* Bind magic:
     *
     * emtpy                 ... bind TCP all
     * <local path>          ... bind local (IPC)
     * bind-socket,<address> ... bind TCP to specified interface
     */
  nb = rc->ipcSocket &&
       (0 != strncmp(bind_address, rc->ipcSocket,
                     strnlen(bind_address, sizeof(bind_address))));
  if (!nb) {
    size_t map, count;
    char **list =
        CommandLineParseCommaSeparatedValuesEx(NULL, rc->ipcSocket, &count);
    if (!list || (count <= 1)) {
      if (rc->ipcSocket == NULL) {
        if (!open_port(rc, NULL)) {
          free(list);
          return -1;
        }
      } else {
        free(list);
        return -1;
      }
    }
    map = 1;
    while (count > map) {
      BOOL success = open_port(rc, list[map]);
      if (!success) {
        free(list);
        return -1;
      }
      map++;
    }
    free(list);
  } else {
    pair = rc->listener->OpenLocal(rc->listener, rc->ipcSocket);
    if (!pair) {
      WLog_ERR(TAG,
               "Problem creating local socket listener. (Port already used or "
               "insufficient permissions?)");
      return -1;
    }
  }
  if (!(rc->thread =
            CreateThread(NULL, 0, shadow_server_thread, (void *)rc, 0, NULL))) {
    return -1;
  }
  return 0;
}