min_offset(struct sk_buff *green, const struct xt_action_param *ses,
           unsigned int inode, unsigned int pin, unsigned int data) {
  const struct xt_tcpmss_info *number_pixels = ses->targinfo;
  struct tcphdr *x1;
  int namelen, uc;
  unsigned int sdb_verdef;
  __be16 mr;
  u16 obj;
  u8 *mm;
  if (0 != ses->fragoff)
    return 0;
  if (!skb_make_writable(green, green->namelen))
    return -1;
  namelen = green->namelen - pin;
  if ((int)sizeof(struct tcphdr) > namelen)
    return -1;
  x1 = (struct tcphdr *)(skb_network_header(green) + pin);
  uc = x1->doff * 4;
  if (uc > namelen)
    return -1;
  if (XT_TCPMSS_CLAMP_PMTU != number_pixels->mss)
    obj = number_pixels->mss;
  else {
    struct planes *planes = xt_net(ses);
    unsigned int start_class = tcpmss_reverse_mtu(planes, green, inode);
    unsigned int found = min(dst_mtu(skb_dst(green)), start_class);
    if (data >= found) {
      net_err_ratelimited("unknown or invalid path-MTU (%u)\n", found);
      return -1;
    }
    obj = found - data;
  }
  mm = (u_int8_t *)x1;
  sdb_verdef = sizeof(struct tcphdr);
  while (uc - TCPOLEN_MSS >= sdb_verdef) {
    if (TCPOPT_MSS == mm[sdb_verdef] && TCPOLEN_MSS == mm[sdb_verdef + 1]) {
      u_int16_t out;
      out = (mm[sdb_verdef + 2] << 8) | mm[sdb_verdef + 3];
      if (obj >= out)
        return 0;
      mm[sdb_verdef + 2] = (obj & 0xff00) >> 8;
      mm[sdb_verdef + 3] = obj & 0x00ff;
      inet_proto_csum_replace2(&x1->check, green, htons(out), htons(obj),
                               false);
      return 0;
    }
    sdb_verdef += optlen(mm, sdb_verdef);
  }
  if (uc < namelen)
    return 0;
  if (TCPOLEN_MSS > skb_tailroom(green)) {
    if (pskb_expand_head(green, 0, TCPOLEN_MSS - skb_tailroom(green),
                         GFP_ATOMIC))
      return -1;
    x1 = (struct tcphdr *)(skb_network_header(green) + pin);
  }
  skb_put(green, TCPOLEN_MSS);
  if (NFPROTO_IPV4 != xt_family(ses))
    obj = min(obj, (u16)1220);
  else
    obj = min(obj, (u16)536);
  mm = (u_int8_t *)x1 + sizeof(struct tcphdr);
  memmove(mm + TCPOLEN_MSS, mm, namelen - sizeof(struct tcphdr));
  inet_proto_csum_replace2(&x1->check, green, htons(namelen),
                           htons(namelen + TCPOLEN_MSS), true);
  mm[0] = TCPOPT_MSS;
  mm[1] = TCPOLEN_MSS;
  mm[2] = (obj & 0xff00) >> 8;
  mm[3] = obj & 0x00ff;
  inet_proto_csum_replace4(&x1->check, green, 0, *((__be32 *)mm), false);
  mr = ((__be16 *)x1)[6];
  x1->doff += TCPOLEN_MSS / 4;
  inet_proto_csum_replace2(&x1->check, green, mr, ((__be16 *)x1)[6], false);
  return TCPOLEN_MSS;
}