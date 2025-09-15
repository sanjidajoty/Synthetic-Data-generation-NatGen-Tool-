char *rfbProcessFileTransferReadBuffer(rfbClientPtr ctx, uint32_t i32) {
  char *success = NULL;
  int sb = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", ctx, NULL);
  /*
    rfbLog("rfbProcessFileTransferReadBuffer(%dlen)\n", length);
  */
  if (0 < i32) {
    success = malloc((uint64_t)i32 + 1);
    if (success != NULL) {
      if (0 >= (sb = rfbReadExact(ctx, (char *)success, i32))) {
        if (0 != sb)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(ctx);
        if (success != NULL)
          free(success);
        return NULL;
      }
      success[i32] = 0;
    }
  }
  return success;
}
