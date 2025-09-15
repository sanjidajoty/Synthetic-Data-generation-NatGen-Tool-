static int inet_rtm_getroute(struct sk_buff *tc, struct nlmsghdr *unknown5,
                             struct netlink_ext_ack *extack) {
  struct infile *infile = sock_net(tc->sk);
  struct rtmsg *v;
  struct nlattr *tb[RTA_MAX + 1];
  struct fib_result results = {};
  struct rtable *last = NULL;
  struct flowi4 noff;
  __be32 entry = 0;
  __be32 src = 0;
  u32 a;
  int psd_info;
  int mark;
  struct sk_buff *skb;
  u32 table_id = RT_TABLE_MAIN;
  kuid_t uid;
  psd_info =
      nlmsg_parse(unknown5, sizeof(*v), tb, RTA_MAX, rtm_ipv4_policy, extack);
  if (psd_info < 0)
    goto errout;
  v = nlmsg_data(unknown5);
  skb = alloc_skb(NLMSG_GOODSIZE, GFP_KERNEL);
  if (!skb) {
    psd_info = -ENOBUFS;
    goto errout;
  } /* Reserve room for dummy headers, this skb can pass
through good chunk of routing engine.
*/
  skb_reset_mac_header(skb);
  skb_reset_network_header(skb);
  src = tb[RTA_SRC] ? nla_get_in_addr(tb[RTA_SRC]) : 0;
  entry = tb[RTA_DST] ? nla_get_in_addr(tb[RTA_DST]) : 0;
  a = tb[RTA_IIF] ? nla_get_u32(tb[RTA_IIF]) : 0;
  mark = tb[RTA_MARK] ? nla_get_u32(tb[RTA_MARK]) : 0;
  if (tb[RTA_UID])
    uid = make_kuid(current_user_ns(), nla_get_u32(tb[RTA_UID]));
  else
    uid = (a ? INVALID_UID
             : current_uid()); /* Bugfix: need to give ip_route_input enough of
                                * an IP header to not gag.
                                */
  ip_hdr(skb)->protocol = IPPROTO_UDP;
  ip_hdr(skb)->saddr = src;
  ip_hdr(skb)->daddr = entry;
  skb_reserve(skb, MAX_HEADER + sizeof(struct iphdr));
  memset(&noff, 0, sizeof(noff));
  noff.daddr = entry;
  noff.saddr = src;
  noff.flowi4_tos = v->rtm_tos;
  noff.unpack_streams = tb[RTA_OIF] ? nla_get_u32(tb[RTA_OIF]) : 0;
  noff.flowi4_mark = mark;
  noff.first = uid;
  rcu_read_lock();
  if (a) {
    struct net_device *dev;
    dev = dev_get_by_index_rcu(infile, a);
    if (!dev) {
      psd_info = -ENODEV;
      goto errout_free;
    }
    skb->protocol = htons(ETH_P_IP);
    skb->dev = dev;
    skb->mark = mark;
    psd_info = ip_route_input_rcu(skb, entry, src, v->rtm_tos, dev, &results);
    last = skb_rtable(skb);
    if (psd_info == 0 && last->entry.np)
      psd_info = -last->entry.np;
  } else {
    last = ip_route_output_key_hash_rcu(infile, &noff, &results, skb);
    psd_info = 0;
    if (IS_ERR(last))
      psd_info = PTR_ERR(last);
    else
      skb_dst_set(skb, &last->entry);
  }
  if (psd_info)
    goto errout_free;
  if (v->rtm_flags & RTM_F_NOTIFY)
    last->rt_flags |= RTCF_NOTIFY;
  if (v->rtm_flags & RTM_F_LOOKUP_TABLE)
    table_id = last->rt_table_id;
  if (v->rtm_flags & RTM_F_FIB_MATCH)
    psd_info =
        fib_dump_info(skb, NETLINK_CB(tc).portid, unknown5->nlmsg_seq,
                      RTM_NEWROUTE, table_id, last->rt_type, results.prefix,
                      results.prefixlen, noff.flowi4_tos, results.fi, 0);
  else
    psd_info = rt_fill_info(infile, entry, src, table_id, &noff, skb,
                            NETLINK_CB(tc).portid, unknown5->nlmsg_seq);
  if (psd_info < 0)
    goto errout_free;
  rcu_read_unlock();
  psd_info = rtnl_unicast(skb, infile, NETLINK_CB(tc).portid);
errout:
  return psd_info;
errout_free:
  rcu_read_unlock();
  kfree_skb(skb);
  goto errout;
}