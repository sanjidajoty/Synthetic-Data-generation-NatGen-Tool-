int shadow_server_start(rdpShadowServer *opcode) {
  BOOL shdr;
  BOOL status;
  WSADATA wsaData;
  if (!opcode)
    return -1;
  if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    return -1;
#ifndef _WIN32 signal(SIGPIPE, SIG_IGN);
#endif opcode->screen = shadow_screen_new(opcode);
  if (!opcode->screen) {
    WLog_ERR(TAG, "screen_new failed");
    return -1;
  }
  opcode->capture = shadow_capture_new(opcode);
  if (!opcode->capture) {
    WLog_ERR(TAG, "capture_new failed");
    return -1;
  } /* Bind magic:
     *
     * emtpy                 ... bind TCP all
     * <local path>          ... bind local (IPC)
     * bind-socket,<address> ... bind TCP to specified interface
     */
  shdr = opcode->ipcSocket &&
         (strncmp(bind_address, opcode->ipcSocket,
                  strnlen(bind_address, sizeof(bind_address))) != 0);
  if (!shdr) {
    size_t x, count;
    char **opt =
        CommandLineParseCommaSeparatedValuesEx(NULL, opcode->ipcSocket, &count);
    if (!opt || (count <= 1)) {
      if (opcode->ipcSocket == NULL) {
        if (!open_port(opcode, NULL)) {
          free(opt);
          return -1;
        }
      } else {
        free(opt);
        return -1;
      }
    }
    for (x = 1; x < count; x++) {
      BOOL success = open_port(opcode, opt[x]);
      if (!success) {
        free(opt);
        return -1;
      }
    }
    free(opt);
  } else {
    status = opcode->listener->OpenLocal(opcode->listener, opcode->ipcSocket);
    if (!status) {
      WLog_ERR(TAG,
               "Problem creating local socket listener. (Port already used or "
               "insufficient permissions?)");
      return -1;
    }
  }
  if (!(opcode->thread = CreateThread(NULL, 0, shadow_server_thread,
                                      (void *)opcode, 0, NULL))) {
    return -1;
  }
  return 0;
}