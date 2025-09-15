char *rfbProcessFileTransferReadBuffer(rfbClientPtr sk, uint32_t length) {
  char *fdc = NULL;
  int n = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", sk, NULL);
  if (0 < length) {
    fdc = malloc((uint64_t)length + 1);
    if (fdc != NULL) {
      if (0 >= (n = rfbReadExact(sk, (char *)fdc, length))) {
        if (0 != n)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(sk);
        if (fdc != NULL)
          free(fdc);
        return NULL;
      }
      fdc[length] = 0;
    }
  }
  return fdc;
}
