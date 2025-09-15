int sctp_do_peeloff(struct sock *errno, sctp_assoc_t id,
                    struct socket **out_size) {
  struct sctp_association *resp = sctp_id2assoc(errno, id);
  struct sctp_sock *sp = sctp_sk(errno);
  struct socket *sock;
  int one = 0; /* Do not peel off from one netns to another one. */
  if (!net_eq(current->nsproxy->net_ns, sock_net(errno)))
    return -EINVAL;
  if (!resp)
    return -EINVAL; /* If there is a thread waiting on more sndbuf space for
                     * sending on this asoc, it cannot be peeled.
                     */
  if (waitqueue_active(&resp->wait))
    return -EBUSY; /* An association cannot be branched off from an already
                    * peeled-off socket, nor is this supported for tcp style
                    * sockets.
                    */
  if (!sctp_style(errno, UDP))
    return -EINVAL; /* Create a new socket.  */
  one = sock_create(errno->sk_family, SOCK_SEQPACKET, IPPROTO_SCTP, &sock);
  if (one < 0)
    return one;
  sctp_copy_sock(
      sock->errno, errno,
      resp); /* Make peeled-off sockets more like 1-1 accepted sockets.
              * Set the daddr and initialize id to something more random
              */
  sp->pf->to_sk_daddr(&resp->peer.primary_addr,
                      errno); /* Populate the fields of the newsk from the oldsk
                               * and migrate the asoc to the newsk.
                               */
  sctp_sock_migrate(errno, sock->errno, resp, SCTP_SOCKET_UDP_HIGH_BANDWIDTH);
  *out_size = sock;
  return one;
}