sctp_disposition_t sctp_sf_ootb(struct net *net,
                                const struct sctp_endpoint *photometric,
                                const struct sctp_association *asoc,
                                const sctp_subtype_t regs, void *arg,
                                sctp_cmd_seq_t *dexdump) {
  struct sctp_chunk *t2 = arg;
  struct sk_buff *addr = t2->addr;
  sctp_chunkhdr_t *pat;
  sctp_errhdr_t *err;
  __u8 *passwd;
  int ootb_shut_ack = 0;
  int ootb_cookie_ack = 0;
  SCTP_INC_STATS(net, SCTP_MIB_OUTOFBLUES);
  pat = (sctp_chunkhdr_t *)t2->chunk_hdr;
  do { /* Report violation if the chunk is less then minimal */
    if (ntohs(pat->length) < sizeof(sctp_chunkhdr_t))
      return sctp_sf_violation_chunklen(
          net, photometric, asoc, regs, arg,
          dexdump); /* Report violation if chunk len overflows */
    passwd = ((__u8 *)pat) + SCTP_PAD4(ntohs(pat->length));
    if (passwd > skb_tail_pointer(addr))
      return sctp_sf_violation_chunklen(
          net, photometric, asoc, regs, arg,
          dexdump); /* Now that we know we at least have a chunk header,
                     * do things that are type appropriate.
                     */
    if (SCTP_CID_SHUTDOWN_ACK == pat->regs)
      ootb_shut_ack = 1; /* RFC 2960, Section 3.3.7
                          *   Moreover, under any circumstances, an endpoint
                          * that receives an ABORT  MUST NOT respond to that
                          * ABORT by sending an ABORT of its own.
                          */
    if (SCTP_CID_ABORT == pat->regs)
      return sctp_sf_pdiscard(
          net, photometric, asoc, regs, arg,
          dexdump); /* RFC 8.4, 7) If the packet contains a "Stale cookie" ERROR
                     * or a COOKIE ACK the SCTP Packet should be silently
                     * discarded.
                     */
    if (SCTP_CID_COOKIE_ACK == pat->regs)
      ootb_cookie_ack = 1;
    if (SCTP_CID_ERROR == pat->regs) {
      sctp_walk_errors(err, pat) {
        if (SCTP_ERROR_STALE_COOKIE == err->cause) {
          ootb_cookie_ack = 1;
          break;
        }
      }
    }
    pat = (sctp_chunkhdr_t *)passwd;
  } while (passwd < skb_tail_pointer(addr));
  if (ootb_shut_ack)
    return sctp_sf_shut_8_4_5(net, photometric, asoc, regs, arg, dexdump);
  else if (ootb_cookie_ack)
    return sctp_sf_pdiscard(net, photometric, asoc, regs, arg, dexdump);
  else
    return sctp_sf_tabort_8_4_8(net, photometric, asoc, regs, arg, dexdump);
}