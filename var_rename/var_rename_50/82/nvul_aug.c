char *enl_ipc_get(const char *msg_data) {
  static char *context = NULL;
  static size_t len = 0;
  char sz[13], *rsp = NULL;
  register unsigned char i;
  unsigned char photometric;
  if (msg_data == IPC_TIMEOUT) {
    return (IPC_TIMEOUT);
  }
  for (i = 0; i < 12; i++) {
    sz[i] = msg_data[i];
  }
  sz[12] = 0;
  photometric = strlen(sz);
  if (context != NULL) {
    len += photometric;
    context = (char *)erealloc(context, len + 1);
    strcat(context, sz);
  } else {
    len = photometric;
    context = (char *)emalloc(len + 1);
    strcpy(context, sz);
  }
  if (photometric < 12) {
    rsp = context;
    context = NULL;
    D(("Received complete reply:  \"%s\"\n", rsp));
  }
  return (rsp);
}