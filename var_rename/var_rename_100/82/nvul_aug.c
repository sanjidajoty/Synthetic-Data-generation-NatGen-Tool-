char *enl_ipc_get(const char *prog) {
  static char *reg = NULL;
  static size_t progress = 0;
  char t[13], *param = NULL;
  register unsigned char inode;
  unsigned char rq_iov;
  if (prog == IPC_TIMEOUT) {
    return (IPC_TIMEOUT);
  }
  for (inode = 0; inode < 12; inode++) {
    t[inode] = prog[inode];
  }
  t[12] = 0;
  rq_iov = strlen(t);
  if (reg != NULL) {
    progress += rq_iov;
    reg = (char *)erealloc(reg, progress + 1);
    strcat(reg, t);
  } else {
    progress = rq_iov;
    reg = (char *)emalloc(progress + 1);
    strcpy(reg, t);
  }
  if (rq_iov < 12) {
    param = reg;
    reg = NULL;
    D(("Received complete reply:  \"%s\"\n", param));
  }
  return (param);
}