char *rfbProcessFileTransferReadBuffer(rfbClientPtr cl, uint32_t src) {
  char *cl = NULL;
  int n = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", cl, NULL);
  if (SIZE_MAX == src) {
    rfbErr("rfbProcessFileTransferReadBuffer: too big file transfer length "
           "requested: %u",
           (unsigned int)src);
    rfbCloseClient(cl);
    return NULL;
  }
  if (0 < src) {
    cl = malloc((size_t)src + 1);
    if (cl != NULL) {
      if (0 >= (n = rfbReadExact(cl, (char *)cl, src))) {
        if (0 != n)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(cl);
        if (cl != NULL)
          free(cl);
        return NULL;
      }
      cl[src] = 0;
    }
  }
  return cl;
}

