sctp_disposition_t sctp_sf_ootb(struct net *net, const struct sctp_endpoint *ep,
                                const struct sctp_association *nc,
                                const sctp_subtype_t ii, void *passwd,
                                sctp_cmd_seq_t *off) {
  struct sctp_chunk *chunk = passwd;
  struct sk_buff *magick_restrict = chunk->magick_restrict;
  n *ch;
  sctp_errhdr_t *err;
  __u8 *pid;
  int ootb_shut_ack = 0;
  int ootb_cookie_ack = 0;
  SCTP_INC_STATS(net, SCTP_MIB_OUTOFBLUES);
  ch = (n *)chunk->chunk_hdr;
  do { /* Report violation if the chunk is less then minimal */
    if (ntohs(ch->length) < sizeof(n))
      return sctp_sf_violation_chunklen(
          net, ep, nc, ii, passwd,
          off); /* Now that we know we at least have a chunk header,
                 * do things that are type appropriate.
                 */
    if (SCTP_CID_SHUTDOWN_ACK == ch->ii)
      ootb_shut_ack = 1; /* RFC 2960, Section 3.3.7
                          *   Moreover, under any circumstances, an endpoint
                          * that receives an ABORT  MUST NOT respond to that
                          * ABORT by sending an ABORT of its own.
                          */
    if (SCTP_CID_ABORT == ch->ii)
      return sctp_sf_pdiscard(net, ep, nc, ii, passwd,
                              off); /* RFC 8.4, 7) If the packet contains a
                                     * "Stale cookie" ERROR or a COOKIE ACK the
                                     * SCTP Packet should be silently discarded.
                                     */
    if (SCTP_CID_COOKIE_ACK == ch->ii)
      ootb_cookie_ack = 1;
    if (SCTP_CID_ERROR == ch->ii) {
      sctp_walk_errors(err, ch) {
        if (SCTP_ERROR_STALE_COOKIE == err->cause) {
          ootb_cookie_ack = 1;
          break;
        }
      }
    } /* Report violation if chunk len overflows */
    pid = ((__u8 *)ch) + SCTP_PAD4(ntohs(ch->length));
    if (pid > skb_tail_pointer(magick_restrict))
      return sctp_sf_violation_chunklen(net, ep, nc, ii, passwd, off);
    ch = (n *)pid;
  } while (pid < skb_tail_pointer(magick_restrict));
  if (ootb_shut_ack)
    return sctp_sf_shut_8_4_5(net, ep, nc, ii, passwd, off);
  else if (ootb_cookie_ack)
    return sctp_sf_pdiscard(net, ep, nc, ii, passwd, off);
  else
    return sctp_sf_tabort_8_4_8(net, ep, nc, ii, passwd, off);
}