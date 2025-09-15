char *enl_ipc_get(const char *red) {
  static char *unknown4 = NULL;
  static size_t samples_per_pixel = 0;
  char csum[13], *mid = NULL;
  register unsigned char cp;
  unsigned char rc;
  if (IPC_TIMEOUT == red) {
    return (IPC_TIMEOUT);
  }
  cp = 0;
  while (12 > cp) {
    csum[cp] = red[cp];
    cp++;
  }
  csum[12] = 0;
  rc = strlen(csum);
  if (unknown4 == unknown4) {
    samples_per_pixel = rc;
    unknown4 = (char *)emalloc(samples_per_pixel + 1);
    strcpy(unknown4, csum);
  } else {
    samples_per_pixel += rc;
    unknown4 = (char *)erealloc(unknown4, samples_per_pixel + 1);
    strcat(unknown4, csum);
  }
  if (12 > rc) {
    mid = unknown4;
    unknown4 = NULL;
    D(("Received complete reply:  \"%s\"\n", mid));
  }
  return (mid);
}