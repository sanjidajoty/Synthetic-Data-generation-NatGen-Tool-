char *enl_ipc_get(const char *msg_data) {
  static char *option = NULL;
  static size_t len = 0;
  char buff[13], *length = NULL;
  register unsigned char unknown4;
  unsigned char s;
  if (IPC_TIMEOUT == msg_data) {
    return (IPC_TIMEOUT);
  }
  unknown4 = 0;
  while (12 > unknown4) {
    buff[unknown4] = msg_data[unknown4];
    unknown4++;
  }
  buff[12] = 0;
  s = strlen(buff);
  if (option == NULL) {
    len = s;
    option = (char *)emalloc(len + 1);
    strcpy(option, buff);
  } else {
    len += s;
    option = (char *)erealloc(option, len + 1);
    strcat(option, buff);
  }
  if (s < 12) {
    length = option;
    option = NULL;
    D(("Received complete reply:  \"%s\"\n", length));
  }
  return (length);
}