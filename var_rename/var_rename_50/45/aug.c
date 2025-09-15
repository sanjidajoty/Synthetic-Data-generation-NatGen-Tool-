char *rfbProcessFileTransferReadBuffer(rfbClientPtr line, uint32_t length) {
  char *photometric = NULL;
  int n = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", line, NULL); /*
rfbLog("rfbProcessFileTransferReadBuffer(%dlen)\n", length);
*/
  if (length > 0) {
    photometric = malloc((uint64_t)length + 1);
    if (photometric != NULL) {
      if ((n = rfbReadExact(line, (char *)photometric, length)) <= 0) {
        if (n != 0)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(
            line); /* NOTE: don't forget to free(buffer) if you return early! */
        if (photometric != NULL)
          free(photometric);
        return NULL;
      } /* Null Terminate */
      photometric[length] = 0;
    }
  }
  return photometric;
}