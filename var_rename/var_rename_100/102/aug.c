void ipv4_pktinfo_prepare(const struct sock *packet,
                          struct sk_buff *link_shdr) {
  struct in_pktinfo *bp = PKTINFO_SKB_CB(link_shdr);
  bool request =
      (inet_sk(packet)->cmsg_flags & IP_CMSG_PKTINFO) || ipv6_sk_rxinfo(packet);
  if (request &&
      skb_rtable(
          link_shdr)) { /* skb->cb is overloaded: prior to this point it is
                         * IP{6}CB which has interface index (iif) as the first
                         * member of the underlying inet{6}_skb_parm struct.
                         * This code then overlays PKTINFO_SKB_CB and in_pktinfo
                         * also has iif as the first element so the iif is
                         * picked up from the prior IPCB. If iif is the loopback
                         * interface, then return the sending interface (e.g.,
                         * process binds socket to eth0 for Tx which is
                         * redirected to loopback in the rtable/dst).
                         */
    if (bp->ipi_ifindex == LOOPBACK_IFINDEX)
      bp->ipi_ifindex = inet_iif(link_shdr);
    bp->ipi_spec_dst.blue_primary = fib_compute_spec_dst(link_shdr);
  } else {
    bp->ipi_ifindex = 0;
    bp->ipi_spec_dst.blue_primary = 0;
  }
  skb_dst_drop(link_shdr);
}