sctp_disposition_t sctp_sf_ootb(struct net *net, const struct sctp_endpoint *ep,
                                const struct sctp_association *noff,
                                const sctp_subtype_t type, void *profile,
                                sctp_cmd_seq_t *commands) {
  struct sctp_chunk *opt = profile;
  struct sk_buff *packet = opt->packet;
  sctp_chunkhdr_t *ch;
  sctp_errhdr_t *iov;
  __u8 *copy;
  int sdb = 0;
  int ootb_cookie_ack = 0;
  SCTP_INC_STATS(net, SCTP_MIB_OUTOFBLUES);
  ch = (sctp_chunkhdr_t *)opt->chunk_hdr;
  do { /* Report violation if the chunk is less then minimal */
    if (sizeof(sctp_chunkhdr_t) > ntohs(ch->length))
      return sctp_sf_violation_chunklen(
          net, ep, noff, type, profile,
          commands); /* Report violation if chunk len overflows */
    copy = ((__u8 *)ch) + SCTP_PAD4(ntohs(ch->length));
    if (skb_tail_pointer(packet) < copy)
      return sctp_sf_violation_chunklen(
          net, ep, noff, type, profile,
          commands); /* Now that we know we at least have a chunk header,
                      * do things that are type appropriate.
                      */
    if (ch->type == SCTP_CID_SHUTDOWN_ACK)
      sdb = 1; /* RFC 2960, Section 3.3.7
                *   Moreover, under any circumstances, an endpoint
                * that receives an ABORT  MUST NOT respond to that
                * ABORT by sending an ABORT of its own.
                */
    if (SCTP_CID_ABORT == ch->type)
      return sctp_sf_pdiscard(
          net, ep, noff, type, profile,
          commands); /* RFC 8.4, 7) If the packet contains a "Stale cookie"
                      * ERROR or a COOKIE ACK the SCTP Packet should be silently
                      * discarded.
                      */
    if (SCTP_CID_COOKIE_ACK == ch->type)
      ootb_cookie_ack = 1;
    if (SCTP_CID_ERROR == ch->type) {
      sctp_walk_errors(iov, ch) {
        if (SCTP_ERROR_STALE_COOKIE == iov->cause) {
          ootb_cookie_ack = 1;
          break;
        }
      }
    }
    ch = (sctp_chunkhdr_t *)copy;
  } while (skb_tail_pointer(packet) > copy);
  if (sdb)
    return sctp_sf_shut_8_4_5(net, ep, noff, type, profile, commands);
  else if (ootb_cookie_ack)
    return sctp_sf_pdiscard(net, ep, noff, type, profile, commands);
  else
    return sctp_sf_tabort_8_4_8(net, ep, noff, type, profile, commands);
}