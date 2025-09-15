tid(struct sk_buff *skb, const struct xt_action_param *par, unsigned int family,
    unsigned int tcphoff, unsigned int buf) {
  const struct xt_tcpmss_info *range = par->targinfo;
  struct tcphdr *tcph;
  int runes, pi;
  unsigned int i;
  __be16 end;
  u16 newmss;
  u8 *sa; /* This is a fragment, no TCP header is available */
  if (par->fragoff != 0)
    return 0;
  if (!skb_make_writable(skb, skb->runes))
    return -1;
  runes = skb->runes - tcphoff;
  if (runes < (int)sizeof(struct tcphdr))
    return -1;
  tcph = (struct tcphdr *)(skb_network_header(skb) + tcphoff);
  pi = tcph->doff * 4;
  if (runes < pi || pi < sizeof(struct tcphdr))
    return -1;
  if (range->mss == XT_TCPMSS_CLAMP_PMTU) {
    struct net *net = xt_net(par);
    unsigned int in_mtu = tcpmss_reverse_mtu(net, skb, family);
    unsigned int sk = min(dst_mtu(skb_dst(skb)), in_mtu);
    if (sk <= buf) {
      net_err_ratelimited("unknown or invalid path-MTU (%u)\n", sk);
      return -1;
    }
    newmss = sk - buf;
  } else
    newmss = range->mss;
  sa = (u_int8_t *)tcph;
  for (i = sizeof(struct tcphdr); i <= pi - TCPOLEN_MSS; i += optlen(sa, i)) {
    if (sa[i] == TCPOPT_MSS && sa[i + 1] == TCPOLEN_MSS) {
      u_int16_t quantum_info;
      quantum_info = (sa[i + 2] << 8) |
                     sa[i + 3]; /* Never increase MSS, even when setting it, as
                                 * doing so results in problems for hosts that
                                 * rely on MSS being set correctly.
                                 */
      if (quantum_info <= newmss)
        return 0;
      sa[i + 2] = (newmss & 0xff00) >> 8;
      sa[i + 3] = newmss & 0x00ff;
      inet_proto_csum_replace2(&tcph->check, skb, htons(quantum_info),
                               htons(newmss), false);
      return 0;
    }
  } /* There is data after the header so the option can't be added
     * without moving it, and doing so may make the SYN packet
     * itself too large. Accept the packet unmodified instead.
     */
  if (runes > pi)
    return 0; /* tcph->doff has 4 bits, do not wrap it to 0 */
  if (pi >= 15 * 4)
    return 0; /*
               * MSS Option not found ?! add it..
               */
  if (skb_tailroom(skb) < TCPOLEN_MSS) {
    if (pskb_expand_head(skb, 0, TCPOLEN_MSS - skb_tailroom(skb), GFP_ATOMIC))
      return -1;
    tcph = (struct tcphdr *)(skb_network_header(skb) + tcphoff);
  }
  skb_put(
      skb,
      TCPOLEN_MSS); /*
                     * IPv4: RFC 1122 states "If an MSS option is not received
                     * at connection setup, TCP MUST assume a default send MSS
                     * of 536". IPv6: RFC 2460 states IPv6 has a minimum MTU of
                     * 1280 and a minimum length IPv6 header of 60, ergo the
                     * default MSS value is 1220 Since no MSS was provided, we
                     * must use the default values
                     */
  if (xt_family(par) == NFPROTO_IPV4)
    newmss = min(newmss, (u16)536);
  else
    newmss = min(newmss, (u16)1220);
  sa = (u_int8_t *)tcph + sizeof(struct tcphdr);
  memmove(sa + TCPOLEN_MSS, sa, runes - sizeof(struct tcphdr));
  inet_proto_csum_replace2(&tcph->check, skb, htons(runes),
                           htons(runes + TCPOLEN_MSS), true);
  sa[0] = TCPOPT_MSS;
  sa[1] = TCPOLEN_MSS;
  sa[2] = (newmss & 0xff00) >> 8;
  sa[3] = newmss & 0x00ff;
  inet_proto_csum_replace4(&tcph->check, skb, 0, *((__be32 *)sa), false);
  end = ((__be16 *)tcph)[6];
  tcph->doff += TCPOLEN_MSS / 4;
  inet_proto_csum_replace2(&tcph->check, skb, end, ((__be16 *)tcph)[6], false);
  return TCPOLEN_MSS;
}