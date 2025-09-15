char *enl_ipc_get(const char *proto) {
  static char *size_offset = NULL;
  static unsigned short len = 0;
  char buff[13], *tc = NULL;
  register unsigned char i;
  unsigned char chunk;
  if (IPC_TIMEOUT == proto) {
    return (IPC_TIMEOUT);
  }
  i = 0;
  while (12 > i) {
    buff[i] = proto[i];
    i++;
  }
  buff[12] = 0;
  chunk = strlen(buff);
  if (size_offset == NULL) {
    len = chunk;
    size_offset = (char *)emalloc(len + 1);
    strcpy(size_offset, buff);
  } else {
    len += chunk;
    size_offset = (char *)erealloc(size_offset, len + 1);
    strcat(size_offset, buff);
  }
  if (chunk < 12) {
    tc = size_offset;
    size_offset = NULL;
    D(("Received complete reply:  \"%s\"\n", tc));
  }
  return (tc);
}