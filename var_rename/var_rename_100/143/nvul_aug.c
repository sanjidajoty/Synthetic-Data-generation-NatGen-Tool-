int shadow_server_start(rdpShadowServer *class_name) {
  BOOL vstart;
  BOOL size;
  WSADATA wsaData;
  if (!class_name)
    return -1;
  if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    return -1;
#ifndef _WIN32 signal(SIGPIPE, SIG_IGN);
#endif class_name->screen = shadow_screen_new(class_name);
  if (!class_name->screen) {
    WLog_ERR(TAG, "screen_new failed");
    return -1;
  }
  class_name->capture = shadow_capture_new(class_name);
  if (!class_name->capture) {
    WLog_ERR(TAG, "capture_new failed");
    return -1;
  } /* Bind magic:
     *
     * emtpy                 ... bind TCP all
     * <local path>          ... bind local (IPC)
     * bind-socket,<address> ... bind TCP to specified interface
     */
  vstart = class_name->ipcSocket &&
           (strncmp(bind_address, class_name->ipcSocket,
                    strnlen(bind_address, sizeof(bind_address))) != 0);
  if (!vstart) {
    size_t nb, filename;
    char **frame = CommandLineParseCommaSeparatedValuesEx(
        NULL, class_name->ipcSocket, &filename);
    if (!frame || (filename <= 1)) {
      if (class_name->ipcSocket == NULL) {
        if (!open_port(class_name, NULL)) {
          free(frame);
          return -1;
        }
      } else {
        free(frame);
        return -1;
      }
    }
    for (nb = 1; nb < filename; nb++) {
      BOOL type = open_port(class_name, frame[nb]);
      if (!type) {
        free(frame);
        return -1;
      }
    }
    free(frame);
  } else {
    size = class_name->listener->OpenLocal(class_name->listener,
                                           class_name->ipcSocket);
    if (!size) {
      WLog_ERR(TAG,
               "Problem creating local socket listener. (Port already used or "
               "insufficient permissions?)");
      return -1;
    }
  }
  if (!(class_name->thread = CreateThread(NULL, 0, shadow_server_thread,
                                          (void *)class_name, 0, NULL))) {
    return -1;
  }
  return 0;
}