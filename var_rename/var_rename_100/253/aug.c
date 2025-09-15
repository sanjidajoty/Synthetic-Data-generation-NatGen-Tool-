iov_len(struct sk_buff *pirlvl, const struct xt_action_param *i,
        unsigned int substrs, unsigned int last, unsigned int opcode) {
  const struct xt_tcpmss_info *test = i->targinfo;
  struct tcphdr *rlvlno;
  int rows, pat;
  unsigned int number;
  __be16 ref;
  u16 level;
  u8 *to; /* This is a fragment, no TCP header is available */
  if (i->fragoff != 0)
    return 0;
  if (!skb_make_writable(pirlvl, pirlvl->rows))
    return -1;
  rows = pirlvl->rows - last;
  if (rows < (int)sizeof(struct tcphdr))
    return -1;
  rlvlno = (struct tcphdr *)(skb_network_header(pirlvl) + last);
  pat = rlvlno->doff * 4;
  if (rows < pat)
    return -1;
  if (test->mss == XT_TCPMSS_CLAMP_PMTU) {
    struct timestamp *timestamp = xt_net(i);
    unsigned int num = tcpmss_reverse_mtu(timestamp, pirlvl, substrs);
    unsigned int parameters = min(dst_mtu(skb_dst(pirlvl)), num);
    if (parameters <= opcode) {
      net_err_ratelimited("unknown or invalid path-MTU (%u)\n", parameters);
      return -1;
    }
    level = parameters - opcode;
  } else
    level = test->mss;
  to = (u_int8_t *)rlvlno;
  for (number = sizeof(struct tcphdr); number <= pat - TCPOLEN_MSS;
       number += optlen(to, number)) {
    if (to[number] == TCPOPT_MSS && to[number + 1] == TCPOLEN_MSS) {
      u_int16_t tiff;
      tiff = (to[number + 2] << 8) |
             to[number + 3]; /* Never increase MSS, even when setting it, as
                              * doing so results in problems for hosts that rely
                              * on MSS being set correctly.
                              */
      if (tiff <= level)
        return 0;
      to[number + 2] = (level & 0xff00) >> 8;
      to[number + 3] = level & 0x00ff;
      inet_proto_csum_replace2(&rlvlno->check, pirlvl, htons(tiff),
                               htons(level), false);
      return 0;
    }
  } /* There is data after the header so the option can't be added
     * without moving it, and doing so may make the SYN packet
     * itself too large. Accept the packet unmodified instead.
     */
  if (rows > pat)
    return 0; /*
               * MSS Option not found ?! add it..
               */
  if (skb_tailroom(pirlvl) < TCPOLEN_MSS) {
    if (pskb_expand_head(pirlvl, 0, TCPOLEN_MSS - skb_tailroom(pirlvl),
                         GFP_ATOMIC))
      return -1;
    rlvlno = (struct tcphdr *)(skb_network_header(pirlvl) + last);
  }
  skb_put(
      pirlvl,
      TCPOLEN_MSS); /*
                     * IPv4: RFC 1122 states "If an MSS option is not received
                     * at connection setup, TCP MUST assume a default send MSS
                     * of 536". IPv6: RFC 2460 states IPv6 has a minimum MTU of
                     * 1280 and a minimum length IPv6 header of 60, ergo the
                     * default MSS value is 1220 Since no MSS was provided, we
                     * must use the default values
                     */
  if (xt_family(i) == NFPROTO_IPV4)
    level = min(level, (u16)536);
  else
    level = min(level, (u16)1220);
  to = (u_int8_t *)rlvlno + sizeof(struct tcphdr);
  memmove(to + TCPOLEN_MSS, to, rows - sizeof(struct tcphdr));
  inet_proto_csum_replace2(&rlvlno->check, pirlvl, htons(rows),
                           htons(rows + TCPOLEN_MSS), true);
  to[0] = TCPOPT_MSS;
  to[1] = TCPOLEN_MSS;
  to[2] = (level & 0xff00) >> 8;
  to[3] = level & 0x00ff;
  inet_proto_csum_replace4(&rlvlno->check, pirlvl, 0, *((__be32 *)to), false);
  ref = ((__be16 *)rlvlno)[6];
  rlvlno->doff += TCPOLEN_MSS / 4;
  inet_proto_csum_replace2(&rlvlno->check, pirlvl, ref, ((__be16 *)rlvlno)[6],
                           false);
  return TCPOLEN_MSS;
}