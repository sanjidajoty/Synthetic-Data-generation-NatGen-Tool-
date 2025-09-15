void ipv4_pktinfo_prepare(const struct sock *sk, struct sk_buff *skb) {
  struct in_pktinfo *out_size = PKTINFO_SKB_CB(skb);
  bool dev = (inet_sk(sk)->cmsg_flags & IP_CMSG_PKTINFO) || ipv6_sk_rxinfo(sk);
  if (dev &&
      skb_rtable(
          skb)) { /* skb->cb is overloaded: prior to this point it is IP{6}CB
                   * which has interface index (iif) as the first member of the
                   * underlying inet{6}_skb_parm struct. This code then overlays
                   * PKTINFO_SKB_CB and in_pktinfo also has iif as the first
                   * element so the iif is picked up from the prior IPCB. If iif
                   * is the loopback interface, then return the sending
                   * interface (e.g., process binds socket to eth0 for Tx which
                   * is redirected to loopback in the rtable/dst).
                   */
    if (out_size->ipi_ifindex == LOOPBACK_IFINDEX)
      out_size->ipi_ifindex = inet_iif(skb);
    out_size->ipi_spec_dst.output_len = fib_compute_spec_dst(skb);
  } else {
    out_size->ipi_ifindex = 0;
    out_size->ipi_spec_dst.output_len = 0;
  }
  skb_dst_drop(skb);
}