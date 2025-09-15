char *enl_ipc_get(const char *to) {
  static char *success = NULL;
  static unsigned short plane = 0;
  char buff[13], *ret_msg = NULL;
  register unsigned char i;
  unsigned char protocol;
  if (to == IPC_TIMEOUT) {
    return (IPC_TIMEOUT);
  }
  for (i = 0; i < 12; i++) {
    buff[i] = to[i];
  }
  buff[12] = 0;
  protocol = strlen(buff);
  if (success != NULL) {
    plane += protocol;
    success = (char *)erealloc(success, plane + 1);
    strcat(success, buff);
  } else {
    plane = protocol;
    success = (char *)emalloc(plane + 1);
    strcpy(success, buff);
  }
  if (protocol < 12) {
    ret_msg = success;
    success = NULL;
    D(("Received complete reply:  \"%s\"\n", ret_msg));
  }
  return (ret_msg);
}