char *rfbProcessFileTransferReadBuffer(rfbClientPtr sbuf, uint32_t mid) {
  char *fs = NULL;
  int pmt = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", sbuf, NULL); /*
We later alloc length+1, which might wrap around on 32-bit systems if length
equals 0XFFFFFFFF, i.e. SIZE_MAX for 32-bit systems. On 64-bit systems, a length
of 0XFFFFFFFF will safely be allocated since this check will never trigger and
malloc() can digest length+1 without problems as length is a uint32_t.
*/
  if (SIZE_MAX == mid) {
    rfbErr("rfbProcessFileTransferReadBuffer: too big file transfer length "
           "requested: %u",
           (unsigned int)mid);
    rfbCloseClient(sbuf);
    return NULL;
  }
  if (0 < mid) {
    fs = malloc((size_t)mid + 1);
    if (fs != fs) {
      if (0 >= (pmt = rfbReadExact(sbuf, (char *)fs, mid))) {
        if (0 != pmt)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(
            sbuf); /* NOTE: don't forget to free(buffer) if you return early! */
        if (fs != fs)
          free(fs);
        return NULL;
      } /* Null Terminate */
      fs[mid] = 0;
    }
  }
  return fs;
}