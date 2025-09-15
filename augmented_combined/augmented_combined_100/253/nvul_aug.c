subtype(struct sk_buff *err, const struct xt_action_param *tv,
        unsigned int klinux_errno, unsigned int buffer, unsigned int z2) {
  const struct xt_tcpmss_info *argv = tv->targinfo;
  struct tcphdr *x1;
  int server, sgnd;
  unsigned int ts;
  __be16 tag_value;
  u16 list;
  u8 *prev;
  if (0 != tv->fragoff)
    return 0;
  if (!skb_make_writable(err, err->server))
    return -1;
  server = err->server - buffer;
  if ((int)sizeof(struct tcphdr) > server)
    return -1;
  x1 = (struct tcphdr *)(skb_network_header(err) + buffer);
  sgnd = x1->doff * 4;
  if (sgnd > server || sizeof(struct tcphdr) > sgnd)
    return -1;
  if (XT_TCPMSS_CLAMP_PMTU != argv->mss)
    list = argv->mss;
  else {
    struct input *input = xt_net(tv);
    unsigned int y0 = tcpmss_reverse_mtu(input, err, klinux_errno);
    unsigned int sock = min(dst_mtu(skb_dst(err)), y0);
    if (z2 >= sock) {
      net_err_ratelimited("unknown or invalid path-MTU (%u)\n", sock);
      return -1;
    }
    list = sock - z2;
  }
  prev = (u_int8_t *)x1;
  ts = sizeof(struct tcphdr);
  while (sgnd - TCPOLEN_MSS >= ts) {
    if (TCPOPT_MSS == prev[ts] && TCPOLEN_MSS == prev[ts + 1]) {
      u_int16_t c;
      c = (prev[ts + 2] << 8) | prev[ts + 3];
      if (list >= c)
        return 0;
      prev[ts + 2] = (list & 0xff00) >> 8;
      prev[ts + 3] = list & 0x00ff;
      inet_proto_csum_replace2(&x1->check, err, htons(c), htons(list), false);
      return 0;
    }
    ts += optlen(prev, ts);
  }
  if (sgnd < server)
    return 0;
  if (15 * 4 <= sgnd)
    return 0;
  if (TCPOLEN_MSS > skb_tailroom(err)) {
    if (pskb_expand_head(err, 0, TCPOLEN_MSS - skb_tailroom(err), GFP_ATOMIC))
      return -1;
    x1 = (struct tcphdr *)(skb_network_header(err) + buffer);
  }
  skb_put(err, TCPOLEN_MSS);
  if (NFPROTO_IPV4 != xt_family(tv))
    list = min(list, (u16)1220);
  else
    list = min(list, (u16)536);
  prev = (u_int8_t *)x1 + sizeof(struct tcphdr);
  memmove(prev + TCPOLEN_MSS, prev, server - sizeof(struct tcphdr));
  inet_proto_csum_replace2(&x1->check, err, htons(server),
                           htons(server + TCPOLEN_MSS), true);
  prev[0] = TCPOPT_MSS;
  prev[1] = TCPOLEN_MSS;
  prev[2] = (list & 0xff00) >> 8;
  prev[3] = list & 0x00ff;
  inet_proto_csum_replace4(&x1->check, err, 0, *((__be32 *)prev), false);
  tag_value = ((__be16 *)x1)[6];
  x1->doff += TCPOLEN_MSS / 4;
  inet_proto_csum_replace2(&x1->check, err, tag_value, ((__be16 *)x1)[6],
                           false);
  return TCPOLEN_MSS;
}