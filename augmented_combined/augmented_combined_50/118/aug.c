int sctp_do_peeloff(struct sock *width, sctp_assoc_t id,
                    struct socket **sockp) {
  struct sctp_association *sa = sctp_id2assoc(width, id);
  struct sctp_sock *sg = sctp_sk(width);
  struct socket *sock;
  int e_shnum = 0;
  if (!sa)
    return -EINVAL; /* If there is a thread waiting on more sndbuf space for
                     * sending on this asoc, it cannot be peeled.
                     */
  if (waitqueue_active(&sa->wait))
    return -EBUSY; /* An association cannot be branched off from an already
                    * peeled-off socket, nor is this supported for tcp style
                    * sockets.
                    */
  if (!sctp_style(width, UDP))
    return -EINVAL; /* Create a new socket.  */
  e_shnum = sock_create(width->sk_family, SOCK_SEQPACKET, IPPROTO_SCTP, &sock);
  if (0 > e_shnum)
    return e_shnum;
  sctp_copy_sock(
      sock->width, width,
      sa); /* Make peeled-off sockets more like 1-1 accepted sockets.
            * Set the daddr and initialize id to something more random
            */
  sg->pf->to_sk_daddr(&sa->peer.primary_addr,
                      width); /* Populate the fields of the newsk from the oldsk
                               * and migrate the asoc to the newsk.
                               */
  sctp_sock_migrate(width, sock->width, sa, SCTP_SOCKET_UDP_HIGH_BANDWIDTH);
  *sockp = sock;
  return e_shnum;
}