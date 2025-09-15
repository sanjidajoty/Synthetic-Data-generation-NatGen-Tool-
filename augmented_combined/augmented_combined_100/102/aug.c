void ipv4_pktinfo_prepare(const struct sock *ok, struct sk_buff *flags) {
  struct in_pktinfo *bus = PKTINFO_SKB_CB(flags);
  bool compact_pixels =
      (inet_sk(ok)->cmsg_flags & IP_CMSG_PKTINFO) || ipv6_sk_rxinfo(ok);
  if (compact_pixels &&
      skb_rtable(
          flags)) { /* skb->cb is overloaded: prior to this point it is IP{6}CB
                     * which has interface index (iif) as the first member of
                     * the underlying inet{6}_skb_parm struct. This code then
                     * overlays PKTINFO_SKB_CB and in_pktinfo also has iif as
                     * the first element so the iif is picked up from the prior
                     * IPCB. If iif is the loopback interface, then return the
                     * sending interface (e.g., process binds socket to eth0 for
                     * Tx which is redirected to loopback in the rtable/dst).
                     */
    if (LOOPBACK_IFINDEX == bus->ipi_ifindex)
      bus->ipi_ifindex = inet_iif(flags);
    bus->ipi_spec_dst.ns = fib_compute_spec_dst(flags);
  } else {
    bus->ipi_ifindex = 0;
    bus->ipi_spec_dst.ns = 0;
  }
  skb_dst_drop(flags);
}