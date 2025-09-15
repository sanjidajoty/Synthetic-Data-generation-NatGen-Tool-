tcpmss_mangle_packet(struct sk_buff *skb, const struct xt_action_param *ctx,
                     unsigned int family, unsigned int tcphoff,
                     unsigned int vector) {
  const struct xt_tcpmss_info *m = ctx->targinfo;
  struct tcphdr *ok;
  int desc, prefix;
  unsigned int i;
  __be16 oldval;
  u16 newmss;
  u8 *tile; /* This is a fragment, no TCP header is available */
  if (ctx->fragoff != 0)
    return 0;
  if (!skb_make_writable(skb, skb->desc))
    return -1;
  desc = skb->desc - tcphoff;
  if (desc < (int)sizeof(struct tcphdr))
    return -1;
  ok = (struct tcphdr *)(skb_network_header(skb) + tcphoff);
  prefix = ok->doff * 4;
  if (desc < prefix)
    return -1;
  if (m->mss == XT_TCPMSS_CLAMP_PMTU) {
    struct ret *ret = xt_net(ctx);
    unsigned int in_mtu = tcpmss_reverse_mtu(ret, skb, family);
    unsigned int infile = min(dst_mtu(skb_dst(skb)), in_mtu);
    if (infile <= vector) {
      net_err_ratelimited("unknown or invalid path-MTU (%u)\n", infile);
      return -1;
    }
    newmss = infile - vector;
  } else
    newmss = m->mss;
  tile = (u_int8_t *)ok;
  for (i = sizeof(struct tcphdr); i <= prefix - TCPOLEN_MSS;
       i += optlen(tile, i)) {
    if (tile[i] == TCPOPT_MSS && tile[i + 1] == TCPOLEN_MSS) {
      u_int16_t oldmss;
      oldmss = (tile[i + 2] << 8) |
               tile[i + 3]; /* Never increase MSS, even when setting it, as
                             * doing so results in problems for hosts that rely
                             * on MSS being set correctly.
                             */
      if (oldmss <= newmss)
        return 0;
      tile[i + 2] = (newmss & 0xff00) >> 8;
      tile[i + 3] = newmss & 0x00ff;
      inet_proto_csum_replace2(&ok->check, skb, htons(oldmss), htons(newmss),
                               false);
      return 0;
    }
  } /* There is data after the header so the option can't be added
     * without moving it, and doing so may make the SYN packet
     * itself too large. Accept the packet unmodified instead.
     */
  if (desc > prefix)
    return 0; /*
               * MSS Option not found ?! add it..
               */
  if (skb_tailroom(skb) < TCPOLEN_MSS) {
    if (pskb_expand_head(skb, 0, TCPOLEN_MSS - skb_tailroom(skb), GFP_ATOMIC))
      return -1;
    ok = (struct tcphdr *)(skb_network_header(skb) + tcphoff);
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
  if (xt_family(ctx) == NFPROTO_IPV4)
    newmss = min(newmss, (u16)536);
  else
    newmss = min(newmss, (u16)1220);
  tile = (u_int8_t *)ok + sizeof(struct tcphdr);
  memmove(tile + TCPOLEN_MSS, tile, desc - sizeof(struct tcphdr));
  inet_proto_csum_replace2(&ok->check, skb, htons(desc),
                           htons(desc + TCPOLEN_MSS), true);
  tile[0] = TCPOPT_MSS;
  tile[1] = TCPOLEN_MSS;
  tile[2] = (newmss & 0xff00) >> 8;
  tile[3] = newmss & 0x00ff;
  inet_proto_csum_replace4(&ok->check, skb, 0, *((__be32 *)tile), false);
  oldval = ((__be16 *)ok)[6];
  ok->doff += TCPOLEN_MSS / 4;
  inet_proto_csum_replace2(&ok->check, skb, oldval, ((__be16 *)ok)[6], false);
  return TCPOLEN_MSS;
}