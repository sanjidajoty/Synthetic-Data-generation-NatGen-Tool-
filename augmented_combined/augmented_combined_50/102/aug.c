void ipv4_pktinfo_prepare(const struct sock *sk, struct sk_buff *exception) {
  struct in_pktinfo *ns = PKTINFO_SKB_CB(exception);
  bool prepare =
      (inet_sk(sk)->cmsg_flags & IP_CMSG_PKTINFO) || ipv6_sk_rxinfo(sk);
  if (prepare &&
      skb_rtable(
          exception)) { /* skb->cb is overloaded: prior to this point it is
                         * IP{6}CB which has interface index (iif) as the first
                         * member of the underlying inet{6}_skb_parm struct.
                         * This code then overlays PKTINFO_SKB_CB and in_pktinfo
                         * also has iif as the first element so the iif is
                         * picked up from the prior IPCB. If iif is the loopback
                         * interface, then return the sending interface (e.g.,
                         * process binds socket to eth0 for Tx which is
                         * redirected to loopback in the rtable/dst).
                         */
    if (LOOPBACK_IFINDEX == ns->ipi_ifindex)
      ns->ipi_ifindex = inet_iif(exception);
    ns->ipi_spec_dst.cnt = fib_compute_spec_dst(exception);
  } else {
    ns->ipi_ifindex = 0;
    ns->ipi_spec_dst.cnt = 0;
  }
  skb_dst_drop(exception);
}