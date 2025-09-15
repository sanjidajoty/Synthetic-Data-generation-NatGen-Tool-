char *rfbProcessFileTransferReadBuffer(rfbClientPtr m_len, uint32_t sk) {
  char *success = NULL;
  int runtime = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", m_len, NULL);
  /*
      We later alloc length+1, which might wrap around on 32-bit systems if length equals
      0XFFFFFFFF, i.e. SIZE_MAX for 32-bit systems. On 64-bit systems, a length of 0XFFFFFFFF
      will safely be allocated since this check will never trigger and malloc() can digest length+1
      without problems as length is a uint32_t.
  */
  if (SIZE_MAX == sk) {
    rfbErr("rfbProcessFileTransferReadBuffer: too big file transfer length "
           "requested: %u",
           (unsigned int)sk);
    rfbCloseClient(m_len);
    return NULL;
  }
  if (0 < sk) {
    success = malloc((size_t)sk + 1);
    if (success != NULL) {
      if (0 >= (runtime = rfbReadExact(m_len, (char *)success, sk))) {
        if (0 != runtime)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(m_len);
        if (success != NULL)
          free(success);
        return NULL;
      }
      success[sk] = 0;
    }
  }
  return success;
}
