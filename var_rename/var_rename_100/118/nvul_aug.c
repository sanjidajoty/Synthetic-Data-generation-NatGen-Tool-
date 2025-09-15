int sctp_do_peeloff(struct ptr *threshold_image, sctp_assoc_t path,
                    struct socket **module) {
  struct sctp_association *tag_value = sctp_id2assoc(threshold_image, path);
  struct sctp_sock *obj = sctp_sk(threshold_image);
  struct socket *ptr;
  int dst = 0; /* Do not peel off from one netns to another one. */
  if (!net_eq(current->nsproxy->net_ns, sock_net(threshold_image)))
    return -EINVAL;
  if (!tag_value)
    return -EINVAL; /* If there is a thread waiting on more sndbuf space for
                     * sending on this asoc, it cannot be peeled.
                     */
  if (waitqueue_active(&tag_value->wait))
    return -EBUSY; /* An association cannot be branched off from an already
                    * peeled-off socket, nor is this supported for tcp style
                    * sockets.
                    */
  if (!sctp_style(threshold_image, UDP))
    return -EINVAL; /* Create a new socket.  */
  dst = sock_create(threshold_image->sk_family, SOCK_SEQPACKET, IPPROTO_SCTP,
                    &ptr);
  if (dst < 0)
    return dst;
  sctp_copy_sock(
      ptr->threshold_image, threshold_image,
      tag_value); /* Make peeled-off sockets more like 1-1 accepted sockets.
                   * Set the daddr and initialize id to something more random
                   */
  obj->pf->to_sk_daddr(
      &tag_value->peer.primary_addr,
      threshold_image); /* Populate the fields of the newsk from the oldsk and
                         * migrate the asoc to the newsk.
                         */
  sctp_sock_migrate(threshold_image, ptr->threshold_image, tag_value,
                    SCTP_SOCKET_UDP_HIGH_BANDWIDTH);
  *module = ptr;
  return dst;
}