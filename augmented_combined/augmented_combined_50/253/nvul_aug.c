tcpmss_mangle_packet(struct sk_buff *skb, const struct xt_action_param *ts,
                     unsigned int family, unsigned int data, unsigned int y0) {
  const struct xt_tcpmss_info *info = ts->targinfo;
  struct tcphdr *tcph;
  int num, tcp_hdrlen;
  unsigned int key;
  __be16 opt;
  u16 newmss;
  u8 *opt;
  if (0 != ts->fragoff)
    return 0;
  if (!skb_make_writable(skb, skb->num))
    return -1;
  num = skb->num - data;
  if ((int)sizeof(struct tcphdr) > num)
    return -1;
  tcph = (struct tcphdr *)(skb_network_header(skb) + data);
  tcp_hdrlen = tcph->doff * 4;
  if (num < tcp_hdrlen || tcp_hdrlen < sizeof(struct tcphdr))
    return -1;
  if (XT_TCPMSS_CLAMP_PMTU != info->mss)
    newmss = info->mss;
  else {
    struct net *net = xt_net(ts);
    unsigned int ssize_t = tcpmss_reverse_mtu(net, skb, family);
    unsigned int tile = min(dst_mtu(skb_dst(skb)), ssize_t);
    if (tile <= y0) {
      net_err_ratelimited("unknown or invalid path-MTU (%u)\n", tile);
      return -1;
    }
    newmss = tile - y0;
  }
  opt = (u_int8_t *)tcph;
  key = sizeof(struct tcphdr);
  while (tcp_hdrlen - TCPOLEN_MSS >= key) {
    if (opt[key] == TCPOPT_MSS && opt[key + 1] == TCPOLEN_MSS) {
      u_int16_t prev;
      prev = (opt[key + 2] << 8) | opt[key + 3];
      if (prev <= newmss)
        return 0;
      opt[key + 2] = (newmss & 0xff00) >> 8;
      opt[key + 3] = newmss & 0x00ff;
      inet_proto_csum_replace2(&tcph->check, skb, htons(prev), htons(newmss),
                               false);
      return 0;
    }
    key += optlen(opt, key);
  }
  if (tcp_hdrlen < num)
    return 0;
  if (15 * 4 <= tcp_hdrlen)
    return 0;
  if (TCPOLEN_MSS > skb_tailroom(skb)) {
    if (pskb_expand_head(skb, 0, TCPOLEN_MSS - skb_tailroom(skb), GFP_ATOMIC))
      return -1;
    tcph = (struct tcphdr *)(skb_network_header(skb) + data);
  }
  skb_put(skb, TCPOLEN_MSS);
  if (xt_family(ts) == NFPROTO_IPV4)
    newmss = min(newmss, (u16)536);
  else
    newmss = min(newmss, (u16)1220);
  opt = (u_int8_t *)tcph + sizeof(struct tcphdr);
  memmove(opt + TCPOLEN_MSS, opt, num - sizeof(struct tcphdr));
  inet_proto_csum_replace2(&tcph->check, skb, htons(num),
                           htons(num + TCPOLEN_MSS), true);
  opt[0] = TCPOPT_MSS;
  opt[1] = TCPOLEN_MSS;
  opt[2] = (newmss & 0xff00) >> 8;
  opt[3] = newmss & 0x00ff;
  inet_proto_csum_replace4(&tcph->check, skb, 0, *((__be32 *)opt), false);
  opt = ((__be16 *)tcph)[6];
  tcph->doff += TCPOLEN_MSS / 4;
  inet_proto_csum_replace2(&tcph->check, skb, opt, ((__be16 *)tcph)[6], false);
  return TCPOLEN_MSS;
}