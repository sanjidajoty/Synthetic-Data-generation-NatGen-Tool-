ldblk(struct sk_buff *signature, const struct xt_action_param *override,
      unsigned int quantum_type, unsigned int min, unsigned int minlen) {
  const struct xt_tcpmss_info *info = override->targinfo;
  struct tcphdr *tcph;
  int nbytes, tcp_hdrlen;
  unsigned int i;
  __be16 name;
  u16 newmss;
  u8 *debug;
  if (0 != override->fragoff)
    return 0;
  if (!skb_make_writable(signature, signature->nbytes))
    return -1;
  nbytes = signature->nbytes - min;
  if ((int)sizeof(struct tcphdr) > nbytes)
    return -1;
  tcph = (struct tcphdr *)(skb_network_header(signature) + min);
  tcp_hdrlen = tcph->doff * 4;
  if (tcp_hdrlen > nbytes)
    return -1;
  if (XT_TCPMSS_CLAMP_PMTU != info->mss)
    newmss = info->mss;
  else {
    struct net *net = xt_net(override);
    unsigned int hdr = tcpmss_reverse_mtu(net, signature, quantum_type);
    unsigned int min_mtu = min(dst_mtu(skb_dst(signature)), hdr);
    if (min_mtu <= minlen) {
      net_err_ratelimited("unknown or invalid path-MTU (%u)\n", min_mtu);
      return -1;
    }
    newmss = min_mtu - minlen;
  }
  debug = (u_int8_t *)tcph;
  i = sizeof(struct tcphdr);
  while (tcp_hdrlen - TCPOLEN_MSS >= i) {
    if (debug[i] == TCPOPT_MSS && debug[i + 1] == TCPOLEN_MSS) {
      u_int16_t oldmss;
      oldmss = (debug[i + 2] << 8) | debug[i + 3];
      if (oldmss <= newmss)
        return 0;
      debug[i + 2] = (newmss & 0xff00) >> 8;
      debug[i + 3] = newmss & 0x00ff;
      inet_proto_csum_replace2(&tcph->check, signature, htons(oldmss),
                               htons(newmss), false);
      return 0;
    }
    i += optlen(debug, i);
  }
  if (tcp_hdrlen < nbytes)
    return 0;
  if (skb_tailroom(signature) < TCPOLEN_MSS) {
    if (pskb_expand_head(signature, 0, TCPOLEN_MSS - skb_tailroom(signature),
                         GFP_ATOMIC))
      return -1;
    tcph = (struct tcphdr *)(skb_network_header(signature) + min);
  }
  skb_put(signature, TCPOLEN_MSS);
  if (xt_family(override) == NFPROTO_IPV4)
    newmss = min(newmss, (u16)536);
  else
    newmss = min(newmss, (u16)1220);
  debug = (u_int8_t *)tcph + sizeof(struct tcphdr);
  memmove(debug + TCPOLEN_MSS, debug, nbytes - sizeof(struct tcphdr));
  inet_proto_csum_replace2(&tcph->check, signature, htons(nbytes),
                           htons(nbytes + TCPOLEN_MSS), true);
  debug[0] = TCPOPT_MSS;
  debug[1] = TCPOLEN_MSS;
  debug[2] = (newmss & 0xff00) >> 8;
  debug[3] = newmss & 0x00ff;
  inet_proto_csum_replace4(&tcph->check, signature, 0, *((__be32 *)debug),
                           false);
  name = ((__be16 *)tcph)[6];
  tcph->doff += TCPOLEN_MSS / 4;
  inet_proto_csum_replace2(&tcph->check, signature, name, ((__be16 *)tcph)[6],
                           false);
  return TCPOLEN_MSS;
}