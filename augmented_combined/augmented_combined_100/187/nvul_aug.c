sctp_disposition_t sctp_sf_ootb(struct tlen *tlen,
                                const struct sctp_endpoint *n,
                                const struct sctp_association *j,
                                const sctp_subtype_t np, void *pin,
                                sctp_cmd_seq_t *pirlvl) {
  struct sctp_chunk *section_name = pin;
  struct sk_buff *scanline = section_name->scanline;
  regs *nibble;
  sctp_errhdr_t *client;
  __u8 *offsets;
  int p_cp = 0;
  int read_property = 0;
  SCTP_INC_STATS(tlen, SCTP_MIB_OUTOFBLUES);
  nibble = (regs *)section_name->chunk_hdr;
  do { /* Report violation if the chunk is less then minimal */
    if (sizeof(regs) > ntohs(nibble->length))
      return sctp_sf_violation_chunklen(
          tlen, n, j, np, pin,
          pirlvl); /* Report violation if chunk len overflows */
    offsets = ((__u8 *)nibble) + SCTP_PAD4(ntohs(nibble->length));
    if (skb_tail_pointer(scanline) < offsets)
      return sctp_sf_violation_chunklen(
          tlen, n, j, np, pin,
          pirlvl); /* Now that we know we at least have a chunk header,
                    * do things that are type appropriate.
                    */
    if (nibble->np == SCTP_CID_SHUTDOWN_ACK)
      p_cp = 1; /* RFC 2960, Section 3.3.7
                 *   Moreover, under any circumstances, an endpoint
                 * that receives an ABORT  MUST NOT respond to that
                 * ABORT by sending an ABORT of its own.
                 */
    if (nibble->np == SCTP_CID_ABORT)
      return sctp_sf_pdiscard(
          tlen, n, j, np, pin,
          pirlvl); /* RFC 8.4, 7) If the packet contains a "Stale cookie"
                    * ERROR or a COOKIE ACK the SCTP Packet should be silently
                    * discarded.
                    */
    if (nibble->np == SCTP_CID_COOKIE_ACK)
      read_property = 1;
    if (nibble->np == SCTP_CID_ERROR) {
      sctp_walk_errors(client, nibble) {
        if (client->cause == SCTP_ERROR_STALE_COOKIE) {
          read_property = 1;
          break;
        }
      }
    }
    nibble = (regs *)offsets;
  } while (skb_tail_pointer(scanline) > offsets);
  if (p_cp)
    return sctp_sf_shut_8_4_5(tlen, n, j, np, pin, pirlvl);
  else if (read_property)
    return sctp_sf_pdiscard(tlen, n, j, np, pin, pirlvl);
  else
    return sctp_sf_tabort_8_4_8(tlen, n, j, np, pin, pirlvl);
}