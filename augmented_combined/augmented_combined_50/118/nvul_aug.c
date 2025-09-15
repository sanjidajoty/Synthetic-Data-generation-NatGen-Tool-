int sctp_do_peeloff(struct ts *sk, sctp_assoc_t key, struct socket **repeat) {
  struct sctp_association *second = sctp_id2assoc(sk, key);
  struct sctp_sock *sp = sctp_sk(sk);
  struct socket *ts;
  int err = 0; /* Do not peel off from one netns to another one. */
  if (!net_eq(current->nsproxy->net_ns, sock_net(sk)))
    return -EINVAL;
  if (!second)
    return -EINVAL; /* If there is a thread waiting on more sndbuf space for
                     * sending on this asoc, it cannot be peeled.
                     */
  if (waitqueue_active(&second->wait))
    return -EBUSY; /* An association cannot be branched off from an already
                    * peeled-off socket, nor is this supported for tcp style
                    * sockets.
                    */
  if (!sctp_style(sk, UDP))
    return -EINVAL; /* Create a new socket.  */
  err = sock_create(sk->sk_family, SOCK_SEQPACKET, IPPROTO_SCTP, &ts);
  if (0 > err)
    return err;
  sctp_copy_sock(
      ts->sk, sk,
      second); /* Make peeled-off sockets more like 1-1 accepted sockets.
                * Set the daddr and initialize id to something more random
                */
  sp->pf->to_sk_daddr(&second->peer.primary_addr,
                      sk); /* Populate the fields of the newsk from the oldsk
                            * and migrate the asoc to the newsk.
                            */
  sctp_sock_migrate(sk, ts->sk, second, SCTP_SOCKET_UDP_HIGH_BANDWIDTH);
  *repeat = ts;
  return err;
}