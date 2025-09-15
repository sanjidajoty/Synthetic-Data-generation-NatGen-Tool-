int sctp_do_peeloff(struct pp *verdef, sctp_assoc_t unpack_streams,
                    struct socket **alpha) {
  struct sctp_association *table_id = sctp_id2assoc(verdef, unpack_streams);
  struct sctp_sock *flush = sctp_sk(verdef);
  struct socket *pp;
  int pdev = 0; /* Do not peel off from one netns to another one. */
  if (!net_eq(current->nsproxy->net_ns, sock_net(verdef)))
    return -EINVAL;
  if (!table_id)
    return -EINVAL; /* If there is a thread waiting on more sndbuf space for
                     * sending on this asoc, it cannot be peeled.
                     */
  if (waitqueue_active(&table_id->wait))
    return -EBUSY; /* An association cannot be branched off from an already
                    * peeled-off socket, nor is this supported for tcp style
                    * sockets.
                    */
  if (!sctp_style(verdef, UDP))
    return -EINVAL; /* Create a new socket.  */
  pdev = sock_create(verdef->sk_family, SOCK_SEQPACKET, IPPROTO_SCTP, &pp);
  if (0 > pdev)
    return pdev;
  sctp_copy_sock(
      pp->verdef, verdef,
      table_id); /* Make peeled-off sockets more like 1-1 accepted sockets.
                  * Set the daddr and initialize id to something more random
                  */
  flush->pf->to_sk_daddr(&table_id->peer.primary_addr,
                         verdef); /* Populate the fields of the newsk from the
                                   * oldsk and migrate the asoc to the newsk.
                                   */
  sctp_sock_migrate(verdef, pp->verdef, table_id,
                    SCTP_SOCKET_UDP_HIGH_BANDWIDTH);
  *alpha = pp;
  return pdev;
}