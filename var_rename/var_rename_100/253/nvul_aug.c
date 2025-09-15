version(struct sk_buff *v, const struct xt_action_param *vector,
        unsigned int traits, unsigned int name, unsigned int image) {
  const struct xt_tcpmss_info *ms = vector->targinfo;
  struct tcphdr *from;
  int link_shdr, pkt;
  unsigned int level;
  __be16 test;
  u16 entry;
  u8 *indexes; /* This is a fragment, no TCP header is available */
  if (vector->fragoff != 0)
    return 0;
  if (!skb_make_writable(v, v->link_shdr))
    return -1;
  link_shdr = v->link_shdr - name;
  if (link_shdr < (int)sizeof(struct tcphdr))
    return -1;
  from = (struct tcphdr *)(skb_network_header(v) + name);
  pkt = from->doff * 4;
  if (link_shdr < pkt || pkt < sizeof(struct tcphdr))
    return -1;
  if (ms->mss == XT_TCPMSS_CLAMP_PMTU) {
    struct ic *ic = xt_net(vector);
    unsigned int unknown3 = tcpmss_reverse_mtu(ic, v, traits);
    unsigned int ns = min(dst_mtu(skb_dst(v)), unknown3);
    if (ns <= image) {
      net_err_ratelimited("unknown or invalid path-MTU (%u)\n", ns);
      return -1;
    }
    entry = ns - image;
  } else
    entry = ms->mss;
  indexes = (u_int8_t *)from;
  for (level = sizeof(struct tcphdr); level <= pkt - TCPOLEN_MSS;
       level += optlen(indexes, level)) {
    if (indexes[level] == TCPOPT_MSS && indexes[level + 1] == TCPOLEN_MSS) {
      u_int16_t rqst;
      rqst = (indexes[level + 2] << 8) |
             indexes[level + 3]; /* Never increase MSS, even when setting it, as
                                  * doing so results in problems for hosts that
                                  * rely on MSS being set correctly.
                                  */
      if (rqst <= entry)
        return 0;
      indexes[level + 2] = (entry & 0xff00) >> 8;
      indexes[level + 3] = entry & 0x00ff;
      inet_proto_csum_replace2(&from->check, v, htons(rqst), htons(entry),
                               false);
      return 0;
    }
  } /* There is data after the header so the option can't be added
     * without moving it, and doing so may make the SYN packet
     * itself too large. Accept the packet unmodified instead.
     */
  if (link_shdr > pkt)
    return 0; /* tcph->doff has 4 bits, do not wrap it to 0 */
  if (pkt >= 15 * 4)
    return 0; /*
               * MSS Option not found ?! add it..
               */
  if (skb_tailroom(v) < TCPOLEN_MSS) {
    if (pskb_expand_head(v, 0, TCPOLEN_MSS - skb_tailroom(v), GFP_ATOMIC))
      return -1;
    from = (struct tcphdr *)(skb_network_header(v) + name);
  }
  skb_put(
      v, TCPOLEN_MSS); /*
                        * IPv4: RFC 1122 states "If an MSS option is not
                        * received at connection setup, TCP MUST assume a
                        * default send MSS of 536". IPv6: RFC 2460 states IPv6
                        * has a minimum MTU of 1280 and a minimum length IPv6
                        * header of 60, ergo the default MSS value is 1220 Since
                        * no MSS was provided, we must use the default values
                        */
  if (xt_family(vector) == NFPROTO_IPV4)
    entry = min(entry, (u16)536);
  else
    entry = min(entry, (u16)1220);
  indexes = (u_int8_t *)from + sizeof(struct tcphdr);
  memmove(indexes + TCPOLEN_MSS, indexes, link_shdr - sizeof(struct tcphdr));
  inet_proto_csum_replace2(&from->check, v, htons(link_shdr),
                           htons(link_shdr + TCPOLEN_MSS), true);
  indexes[0] = TCPOPT_MSS;
  indexes[1] = TCPOLEN_MSS;
  indexes[2] = (entry & 0xff00) >> 8;
  indexes[3] = entry & 0x00ff;
  inet_proto_csum_replace4(&from->check, v, 0, *((__be32 *)indexes), false);
  test = ((__be16 *)from)[6];
  from->doff += TCPOLEN_MSS / 4;
  inet_proto_csum_replace2(&from->check, v, test, ((__be16 *)from)[6], false);
  return TCPOLEN_MSS;
}