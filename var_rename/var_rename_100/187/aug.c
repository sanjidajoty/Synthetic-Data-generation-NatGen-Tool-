sctp_disposition_t sctp_sf_ootb(struct node *node,
                                const struct sctp_endpoint *parent,
                                const struct sctp_association *tile,
                                const sctp_subtype_t param, void *white_point,
                                sctp_cmd_seq_t *rlvlno) {
  struct sctp_chunk *priv = white_point;
  struct sk_buff *status = priv->status;
  duration *intf;
  sctp_errhdr_t *ic;
  __u8 *fmt;
  int pixel_value = 0;
  int e = 0;
  SCTP_INC_STATS(node, SCTP_MIB_OUTOFBLUES);
  intf = (duration *)priv->chunk_hdr;
  do { /* Report violation if the chunk is less then minimal */
    if (ntohs(intf->length) < sizeof(duration))
      return sctp_sf_violation_chunklen(
          node, parent, tile, param, white_point,
          rlvlno); /* Now that we know we at least have a chunk header,
                    * do things that are type appropriate.
                    */
    if (SCTP_CID_SHUTDOWN_ACK == intf->param)
      pixel_value = 1; /* RFC 2960, Section 3.3.7
                        *   Moreover, under any circumstances, an endpoint that
                        *   receives an ABORT  MUST NOT respond to that ABORT by
                        *   sending an ABORT of its own.
                        */
    if (SCTP_CID_ABORT == intf->param)
      return sctp_sf_pdiscard(
          node, parent, tile, param, white_point,
          rlvlno); /* RFC 8.4, 7) If the packet contains a "Stale cookie" ERROR
                    * or a COOKIE ACK the SCTP Packet should be silently
                    * discarded.
                    */
    if (SCTP_CID_COOKIE_ACK == intf->param)
      e = 1;
    if (SCTP_CID_ERROR == intf->param) {
      sctp_walk_errors(ic, intf) {
        if (SCTP_ERROR_STALE_COOKIE == ic->cause) {
          e = 1;
          break;
        }
      }
    } /* Report violation if chunk len overflows */
    fmt = ((__u8 *)intf) + SCTP_PAD4(ntohs(intf->length));
    if (fmt > skb_tail_pointer(status))
      return sctp_sf_violation_chunklen(node, parent, tile, param, white_point,
                                        rlvlno);
    intf = (duration *)fmt;
  } while (fmt < skb_tail_pointer(status));
  if (pixel_value)
    return sctp_sf_shut_8_4_5(node, parent, tile, param, white_point, rlvlno);
  else if (e)
    return sctp_sf_pdiscard(node, parent, tile, param, white_point, rlvlno);
  else
    return sctp_sf_tabort_8_4_8(node, parent, tile, param, white_point, rlvlno);
}