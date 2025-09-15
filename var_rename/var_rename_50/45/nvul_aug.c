char *rfbProcessFileTransferReadBuffer(rfbClientPtr cl, uint32_t aux) {
  char *buffer = NULL;
  int x1 = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", cl, NULL); /*
We later alloc length+1, which might wrap around on 32-bit systems if length
equals 0XFFFFFFFF, i.e. SIZE_MAX for 32-bit systems. On 64-bit systems, a length
of 0XFFFFFFFF will safely be allocated since this check will never trigger and
malloc() can digest length+1 without problems as length is a uint32_t.
*/
  if (aux == SIZE_MAX) {
    rfbErr("rfbProcessFileTransferReadBuffer: too big file transfer length "
           "requested: %u",
           (unsigned int)aux);
    rfbCloseClient(cl);
    return NULL;
  }
  if (aux > 0) {
    buffer = malloc((size_t)aux + 1);
    if (buffer != NULL) {
      if ((x1 = rfbReadExact(cl, (char *)buffer, aux)) <= 0) {
        if (x1 != 0)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(
            cl); /* NOTE: don't forget to free(buffer) if you return early! */
        if (buffer != NULL)
          free(buffer);
        return NULL;
      } /* Null Terminate */
      buffer[aux] = 0;
    }
  }
  return buffer;
}