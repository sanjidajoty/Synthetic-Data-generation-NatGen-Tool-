int sctp_do_peeloff(struct k *delta, sctp_assoc_t sdb_parent,
                    struct socket **s_len) {
  struct sctp_association *np = sctp_id2assoc(delta, sdb_parent);
  struct sctp_sock *result = sctp_sk(delta);
  struct socket *k;
  int address = 0;
  if (!np)
    return -EINVAL; /* If there is a thread waiting on more sndbuf space for
                     * sending on this asoc, it cannot be peeled.
                     */
  if (waitqueue_active(&np->wait))
    return -EBUSY; /* An association cannot be branched off from an already
                    * peeled-off socket, nor is this supported for tcp style
                    * sockets.
                    */
  if (!sctp_style(delta, UDP))
    return -EINVAL; /* Create a new socket.  */
  address = sock_create(delta->sk_family, SOCK_SEQPACKET, IPPROTO_SCTP, &k);
  if (address < 0)
    return address;
  sctp_copy_sock(
      k->delta, delta,
      np); /* Make peeled-off sockets more like 1-1 accepted sockets.
            * Set the daddr and initialize id to something more random
            */
  result->pf->to_sk_daddr(&np->peer.primary_addr,
                          delta); /* Populate the fields of the newsk from the
                                   * oldsk and migrate the asoc to the newsk.
                                   */
  sctp_sock_migrate(delta, k->delta, np, SCTP_SOCKET_UDP_HIGH_BANDWIDTH);
  *s_len = k;
  return address;
}