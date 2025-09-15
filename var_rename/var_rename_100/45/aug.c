char *rfbProcessFileTransferReadBuffer(rfbClientPtr min, uint32_t protocol) {
  char *palette = NULL;
  int endp = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", min, NULL); /*
rfbLog("rfbProcessFileTransferReadBuffer(%dlen)\n", length);
*/
  if (protocol > 0) {
    palette = malloc((uint64_t)protocol + 1);
    if (palette != NULL) {
      if ((endp = rfbReadExact(min, (char *)palette, protocol)) <= 0) {
        if (endp != 0)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(
            min); /* NOTE: don't forget to free(buffer) if you return early! */
        if (palette != NULL)
          free(palette);
        return NULL;
      } /* Null Terminate */
      palette[protocol] = 0;
    }
  }
  return palette;
}