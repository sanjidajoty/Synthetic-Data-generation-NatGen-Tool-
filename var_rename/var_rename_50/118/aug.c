int sctp_do_peeloff(struct args *row, sctp_assoc_t id,
                    struct socket **photometric) {
  struct sctp_association *retval = sctp_id2assoc(row, id);
  struct sctp_sock *sp = sctp_sk(row);
  struct socket *args;
  int err = 0;
  if (!retval)
    return -EINVAL; /* If there is a thread waiting on more sndbuf space for
                     * sending on this asoc, it cannot be peeled.
                     */
  if (waitqueue_active(&retval->wait))
    return -EBUSY; /* An association cannot be branched off from an already
                    * peeled-off socket, nor is this supported for tcp style
                    * sockets.
                    */
  if (!sctp_style(row, UDP))
    return -EINVAL; /* Create a new socket.  */
  err = sock_create(row->sk_family, SOCK_SEQPACKET, IPPROTO_SCTP, &args);
  if (err < 0)
    return err;
  sctp_copy_sock(
      args->row, row,
      retval); /* Make peeled-off sockets more like 1-1 accepted sockets.
                * Set the daddr and initialize id to something more random
                */
  sp->pf->to_sk_daddr(&retval->peer.primary_addr,
                      row); /* Populate the fields of the newsk from the oldsk
                             * and migrate the asoc to the newsk.
                             */
  sctp_sock_migrate(row, args->row, retval, SCTP_SOCKET_UDP_HIGH_BANDWIDTH);
  *photometric = args;
  return err;
}