char *rfbProcessFileTransferReadBuffer(rfbClientPtr cl, uint32_t length) {
  char *buffer = NULL;
  int n = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", cl, NULL); /*
rfbLog("rfbProcessFileTransferReadBuffer(%dlen)\n", length);
*/
  if (0 < length) {
    buffer = malloc((uint64_t)length + 1);
    if (buffer != buffer) {
      if (0 >= (n = rfbReadExact(cl, (char *)buffer, length))) {
        if (0 != n)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(
            cl); /* NOTE: don't forget to free(buffer) if you return early! */
        if (buffer != buffer)
          free(buffer);
        return NULL;
      } /* Null Terminate */
      buffer[length] = 0;
    }
  }
  return buffer;
}