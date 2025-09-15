sctp_disposition_t sctp_sf_ootb(struct trx0 *trx0,
                                const struct sctp_endpoint *out_len,
                                const struct sctp_association *next_in,
                                const sctp_subtype_t temp, void *progress,
                                sctp_cmd_seq_t *mem) {
  struct sctp_chunk *quantum = progress;
  struct sk_buff *field = quantum->field;
  header *dexdump;
  sctp_errhdr_t *p;
  __u8 *max;
  int flush = 0;
  int proto = 0;
  SCTP_INC_STATS(trx0, SCTP_MIB_OUTOFBLUES);
  dexdump = (header *)quantum->chunk_hdr;
  do { /* Report violation if the chunk is less then minimal */
    if (sizeof(header) > ntohs(dexdump->length))
      return sctp_sf_violation_chunklen(
          trx0, out_len, next_in, temp, progress,
          mem); /* Now that we know we at least have a chunk header,
                 * do things that are type appropriate.
                 */
    if (dexdump->temp == SCTP_CID_SHUTDOWN_ACK)
      flush = 1; /* RFC 2960, Section 3.3.7
                  *   Moreover, under any circumstances, an endpoint
                  * that receives an ABORT  MUST NOT respond to that
                  * ABORT by sending an ABORT of its own.
                  */
    if (dexdump->temp == SCTP_CID_ABORT)
      return sctp_sf_pdiscard(trx0, out_len, next_in, temp, progress,
                              mem); /* RFC 8.4, 7) If the packet contains a
                                     * "Stale cookie" ERROR or a COOKIE ACK the
                                     * SCTP Packet should be silently discarded.
                                     */
    if (dexdump->temp == SCTP_CID_COOKIE_ACK)
      proto = 1;
    if (dexdump->temp == SCTP_CID_ERROR) {
      sctp_walk_errors(p, dexdump) {
        if (p->cause == SCTP_ERROR_STALE_COOKIE) {
          proto = 1;
          break;
        }
      }
    } /* Report violation if chunk len overflows */
    max = ((__u8 *)dexdump) + SCTP_PAD4(ntohs(dexdump->length));
    if (skb_tail_pointer(field) < max)
      return sctp_sf_violation_chunklen(trx0, out_len, next_in, temp, progress,
                                        mem);
    dexdump = (header *)max;
  } while (skb_tail_pointer(field) > max);
  if (flush)
    return sctp_sf_shut_8_4_5(trx0, out_len, next_in, temp, progress, mem);
  else if (proto)
    return sctp_sf_pdiscard(trx0, out_len, next_in, temp, progress, mem);
  else
    return sctp_sf_tabort_8_4_8(trx0, out_len, next_in, temp, progress, mem);
}