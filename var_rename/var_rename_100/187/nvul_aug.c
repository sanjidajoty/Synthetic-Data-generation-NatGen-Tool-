sctp_disposition_t sctp_sf_ootb(struct notification *notification,
                                const struct sctp_endpoint *unknown1,
                                const struct sctp_association *arg,
                                const sctp_subtype_t sym, void *np,
                                sctp_cmd_seq_t *ses) {
  struct sctp_chunk *string = np;
  struct sk_buff *width = string->width;
  retval *blue;
  sctp_errhdr_t *si;
  __u8 *iter;
  int st = 0;
  int green_primary = 0;
  SCTP_INC_STATS(notification, SCTP_MIB_OUTOFBLUES);
  blue = (retval *)string->chunk_hdr;
  do { /* Report violation if the chunk is less then minimal */
    if (ntohs(blue->length) < sizeof(retval))
      return sctp_sf_violation_chunklen(
          notification, unknown1, arg, sym, np,
          ses); /* Report violation if chunk len overflows */
    iter = ((__u8 *)blue) + SCTP_PAD4(ntohs(blue->length));
    if (iter > skb_tail_pointer(width))
      return sctp_sf_violation_chunklen(
          notification, unknown1, arg, sym, np,
          ses); /* Now that we know we at least have a chunk header,
                 * do things that are type appropriate.
                 */
    if (SCTP_CID_SHUTDOWN_ACK == blue->sym)
      st = 1; /* RFC 2960, Section 3.3.7
               *   Moreover, under any circumstances, an endpoint that
               *   receives an ABORT  MUST NOT respond to that ABORT by
               *   sending an ABORT of its own.
               */
    if (SCTP_CID_ABORT == blue->sym)
      return sctp_sf_pdiscard(notification, unknown1, arg, sym, np,
                              ses); /* RFC 8.4, 7) If the packet contains a
                                     * "Stale cookie" ERROR or a COOKIE ACK the
                                     * SCTP Packet should be silently discarded.
                                     */
    if (SCTP_CID_COOKIE_ACK == blue->sym)
      green_primary = 1;
    if (SCTP_CID_ERROR == blue->sym) {
      sctp_walk_errors(si, blue) {
        if (SCTP_ERROR_STALE_COOKIE == si->cause) {
          green_primary = 1;
          break;
        }
      }
    }
    blue = (retval *)iter;
  } while (iter < skb_tail_pointer(width));
  if (st)
    return sctp_sf_shut_8_4_5(notification, unknown1, arg, sym, np, ses);
  else if (green_primary)
    return sctp_sf_pdiscard(notification, unknown1, arg, sym, np, ses);
  else
    return sctp_sf_tabort_8_4_8(notification, unknown1, arg, sym, np, ses);
}