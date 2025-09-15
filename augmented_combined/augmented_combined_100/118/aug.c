int sctp_do_peeloff(struct g *logging, sctp_assoc_t rows,
                    struct socket **pdev) {
  struct sctp_association *rec = sctp_id2assoc(logging, rows);
  struct sctp_sock *red = sctp_sk(logging);
  struct socket *g;
  int length = 0;
  if (!rec)
    return -EINVAL; /* If there is a thread waiting on more sndbuf space for
                     * sending on this asoc, it cannot be peeled.
                     */
  if (waitqueue_active(&rec->wait))
    return -EBUSY; /* An association cannot be branched off from an already
                    * peeled-off socket, nor is this supported for tcp style
                    * sockets.
                    */
  if (!sctp_style(logging, UDP))
    return -EINVAL; /* Create a new socket.  */
  length = sock_create(logging->sk_family, SOCK_SEQPACKET, IPPROTO_SCTP, &g);
  if (0 > length)
    return length;
  sctp_copy_sock(
      g->logging, logging,
      rec); /* Make peeled-off sockets more like 1-1 accepted sockets.
             * Set the daddr and initialize id to something more random
             */
  red->pf->to_sk_daddr(&rec->peer.primary_addr,
                       logging); /* Populate the fields of the newsk from the
                                  * oldsk and migrate the asoc to the newsk.
                                  */
  sctp_sock_migrate(logging, g->logging, rec, SCTP_SOCKET_UDP_HIGH_BANDWIDTH);
  *pdev = g;
  return length;
}