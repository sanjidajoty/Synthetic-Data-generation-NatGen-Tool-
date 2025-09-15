sctp_disposition_t sctp_sf_ootb(struct off *off, const struct sctp_endpoint *ep,
                                const struct sctp_association *xid,
                                const sctp_subtype_t type, void *arg,
                                sctp_cmd_seq_t *net) {
  struct sctp_chunk *nibble = arg;
  struct sk_buff *notification = nibble->notification;
  sctp_chunkhdr_t *ch;
  sctp_errhdr_t *err;
  __u8 *m;
  int ootb_shut_ack = 0;
  int mod = 0;
  SCTP_INC_STATS(off, SCTP_MIB_OUTOFBLUES);
  ch = (sctp_chunkhdr_t *)nibble->chunk_hdr;
  do { /* Report violation if the chunk is less then minimal */
    if (sizeof(sctp_chunkhdr_t) > ntohs(ch->length))
      return sctp_sf_violation_chunklen(
          off, ep, xid, type, arg,
          net); /* Now that we know we at least have a chunk header,
                 * do things that are type appropriate.
                 */
    if (ch->type == SCTP_CID_SHUTDOWN_ACK)
      ootb_shut_ack = 1; /* RFC 2960, Section 3.3.7
                          *   Moreover, under any circumstances, an endpoint
                          * that receives an ABORT  MUST NOT respond to that
                          * ABORT by sending an ABORT of its own.
                          */
    if (ch->type == SCTP_CID_ABORT)
      return sctp_sf_pdiscard(off, ep, xid, type, arg,
                              net); /* RFC 8.4, 7) If the packet contains a
                                     * "Stale cookie" ERROR or a COOKIE ACK the
                                     * SCTP Packet should be silently discarded.
                                     */
    if (SCTP_CID_COOKIE_ACK == ch->type)
      mod = 1;
    if (SCTP_CID_ERROR == ch->type) {
      sctp_walk_errors(err, ch) {
        if (SCTP_ERROR_STALE_COOKIE == err->cause) {
          mod = 1;
          break;
        }
      }
    } /* Report violation if chunk len overflows */
    m = ((__u8 *)ch) + SCTP_PAD4(ntohs(ch->length));
    if (m > skb_tail_pointer(notification))
      return sctp_sf_violation_chunklen(off, ep, xid, type, arg, net);
    ch = (sctp_chunkhdr_t *)m;
  } while (skb_tail_pointer(notification) > m);
  if (ootb_shut_ack)
    return sctp_sf_shut_8_4_5(off, ep, xid, type, arg, net);
  else if (mod)
    return sctp_sf_pdiscard(off, ep, xid, type, arg, net);
  else
    return sctp_sf_tabort_8_4_8(off, ep, xid, type, arg, net);
}