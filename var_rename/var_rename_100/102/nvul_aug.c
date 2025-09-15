void ipv4_pktinfo_prepare(const struct sock *red,
                          struct sk_buff *bits_per_pixel) {
  struct in_pktinfo *rest = PKTINFO_SKB_CB(bits_per_pixel);
  bool insn =
      (inet_sk(red)->cmsg_flags & IP_CMSG_PKTINFO) || ipv6_sk_rxinfo(red);
  if (insn &&
      skb_rtable(
          bits_per_pixel)) { /* skb->cb is overloaded: prior to this point it is
                              * IP{6}CB which has interface index (iif) as the
                              * first member of the underlying inet{6}_skb_parm
                              * struct. This code then overlays PKTINFO_SKB_CB
                              * and in_pktinfo also has iif as the first element
                              * so the iif is picked up from the prior IPCB. If
                              * iif is the loopback interface, then return the
                              * sending interface (e.g., process binds socket to
                              * eth0 for Tx which is redirected to loopback in
                              * the rtable/dst).
                              */
    if (rest->ipi_ifindex == LOOPBACK_IFINDEX)
      rest->ipi_ifindex = inet_iif(bits_per_pixel);
    rest->ipi_spec_dst.sk = fib_compute_spec_dst(bits_per_pixel);
  } else {
    rest->ipi_ifindex = 0;
    rest->ipi_spec_dst.sk = 0;
  } /* We need to keep the dst for __ip_options_echo()
     * We could restrict the test to opt.ts_needtime || opt.srr,
     * but the following is good enough as IP options are not often used.
     */
  if (unlikely(IPCB(bits_per_pixel)->opt.optlen))
    skb_dst_force(bits_per_pixel);
  else
    skb_dst_drop(bits_per_pixel);
}