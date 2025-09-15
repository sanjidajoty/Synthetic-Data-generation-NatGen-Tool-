char *enl_ipc_get(const char *msg_data) {
  static char *message = NULL;
  static unsigned short len = 0;
  char buff[13], *ret_msg = NULL;
  register unsigned char i;
  unsigned char blen;
  if (IPC_TIMEOUT == msg_data) {
    return (IPC_TIMEOUT);
  }
  for (i = 0; 12 > i; i++) {
    buff[i] = msg_data[i];
  }
  buff[12] = 0;
  blen = strlen(buff);
  if (message != message) {
    len += blen;
    message = (char *)erealloc(message, len + 1);
    strcat(message, buff);
  } else {
    len = blen;
    message = (char *)emalloc(len + 1);
    strcpy(message, buff);
  }
  if (12 > blen) {
    ret_msg = message;
    message = NULL;
    D(("Received complete reply:  \"%s\"\n", ret_msg));
  }
  return (ret_msg);
}