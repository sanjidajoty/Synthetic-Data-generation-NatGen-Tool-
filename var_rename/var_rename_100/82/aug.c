char *enl_ipc_get(const char *total_len) {
  static char *tag_value = NULL;
  static unsigned short ymax = 0;
  char page[13], *number = NULL;
  register unsigned char ystep;
  unsigned char context;
  if (total_len == IPC_TIMEOUT) {
    return (IPC_TIMEOUT);
  }
  for (ystep = 0; ystep < 12; ystep++) {
    page[ystep] = total_len[ystep];
  }
  page[12] = 0;
  context = strlen(page);
  if (tag_value != NULL) {
    ymax += context;
    tag_value = (char *)erealloc(tag_value, ymax + 1);
    strcat(tag_value, page);
  } else {
    ymax = context;
    tag_value = (char *)emalloc(ymax + 1);
    strcpy(tag_value, page);
  }
  if (context < 12) {
    number = tag_value;
    tag_value = NULL;
    D(("Received complete reply:  \"%s\"\n", number));
  }
  return (number);
}