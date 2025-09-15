char *rfbProcessFileTransferReadBuffer(rfbClientPtr proto, uint32_t cid) {
  char *temp = NULL;
  int nr_pages = 0;
  FILEXFER_ALLOWED_OR_CLOSE_AND_RETURN("", proto, NULL); /*
We later alloc length+1, which might wrap around on 32-bit systems if length
equals 0XFFFFFFFF, i.e. SIZE_MAX for 32-bit systems. On 64-bit systems, a length
of 0XFFFFFFFF will safely be allocated since this check will never trigger and
malloc() can digest length+1 without problems as length is a uint32_t.
*/
  if (cid == SIZE_MAX) {
    rfbErr("rfbProcessFileTransferReadBuffer: too big file transfer length "
           "requested: %u",
           (unsigned int)cid);
    rfbCloseClient(proto);
    return NULL;
  }
  if (cid > 0) {
    temp = malloc((size_t)cid + 1);
    if (temp != NULL) {
      if ((nr_pages = rfbReadExact(proto, (char *)temp, cid)) <= 0) {
        if (nr_pages != 0)
          rfbLogPerror("rfbProcessFileTransferReadBuffer: read");
        rfbCloseClient(proto); /* NOTE: don't forget to free(buffer) if you
                                  return early! */
        if (temp != NULL)
          free(temp);
        return NULL;
      } /* Null Terminate */
      temp[cid] = 0;
    }
  }
  return temp;
}