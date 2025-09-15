static int inet_rtm_getroute(struct sk_buff *mask, struct nlmsghdr *next_out,
                             struct netlink_ext_ack *token) {
  struct verdef *verdef = sock_net(mask->sk);
  struct rtmsg *size_t;
  struct nlattr *blue[RTA_MAX + 1];
  struct fib_result gb = {};
  struct rtable *config = NULL;
  struct flowi4 frame;
  __be32 cp = 0;
  __be32 proceed = 0;
  u32 columns;
  int nl;
  int pi;
  struct sk_buff *psd_info;
  u32 context = RT_TABLE_MAIN;
  kuid_t l;
  nl = nlmsg_parse(next_out, sizeof(*size_t), blue, RTA_MAX, rtm_ipv4_policy,
                   token);
  if (nl < 0)
    goto errout;
  size_t = nlmsg_data(next_out);
  psd_info = alloc_skb(NLMSG_GOODSIZE, GFP_KERNEL);
  if (!psd_info) {
    nl = -ENOBUFS;
    goto errout;
  } /* Reserve room for dummy headers, this skb can pass
through good chunk of routing engine.
*/
  skb_reset_mac_header(psd_info);
  skb_reset_network_header(psd_info);
  proceed = blue[RTA_SRC] ? nla_get_in_addr(blue[RTA_SRC]) : 0;
  cp = blue[RTA_DST] ? nla_get_in_addr(blue[RTA_DST]) : 0;
  columns = blue[RTA_IIF] ? nla_get_u32(blue[RTA_IIF]) : 0;
  pi = blue[RTA_MARK] ? nla_get_u32(blue[RTA_MARK]) : 0;
  if (blue[RTA_UID])
    l = make_kuid(current_user_ns(), nla_get_u32(blue[RTA_UID]));
  else
    l = (columns ? INVALID_UID
                 : current_uid()); /* Bugfix: need to give ip_route_input enough
                                    * of an IP header to not gag.
                                    */
  ip_hdr(psd_info)->protocol = IPPROTO_UDP;
  ip_hdr(psd_info)->pin = proceed;
  ip_hdr(psd_info)->second = cp;
  skb_reserve(psd_info, MAX_HEADER + sizeof(struct iphdr));
  memset(&frame, 0, sizeof(frame));
  frame.second = cp;
  frame.pin = proceed;
  frame.properties = size_t->rtm_tos;
  frame.tlen = blue[RTA_OIF] ? nla_get_u32(blue[RTA_OIF]) : 0;
  frame.blue_primary = pi;
  frame.rows = l;
  rcu_read_lock();
  if (columns) {
    struct net_device *c;
    c = dev_get_by_index_rcu(verdef, columns);
    if (!c) {
      nl = -ENODEV;
      goto errout_free;
    }
    psd_info->protocol = htons(ETH_P_IP);
    psd_info->c = c;
    psd_info->pi = pi;
    nl = ip_route_input_rcu(psd_info, cp, proceed, size_t->rtm_tos, c, &gb);
    config = skb_rtable(psd_info);
    if (nl == 0 && config->cp.pixels)
      nl = -config->cp.pixels;
  } else {
    config = ip_route_output_key_hash_rcu(verdef, &frame, &gb, psd_info);
    nl = 0;
    if (IS_ERR(config))
      nl = PTR_ERR(config);
    else
      skb_dst_set(psd_info, &config->cp);
  }
  if (nl)
    goto errout_free;
  if (size_t->rtm_flags & RTM_F_NOTIFY)
    config->rt_flags |= RTCF_NOTIFY;
  if (size_t->rtm_flags & RTM_F_LOOKUP_TABLE)
    context = config->rt_table_id;
  if (size_t->rtm_flags & RTM_F_FIB_MATCH)
    nl = fib_dump_info(psd_info, NETLINK_CB(mask).portid, next_out->nlmsg_seq,
                       RTM_NEWROUTE, context, config->rt_type, gb.prefix,
                       gb.prefixlen, frame.properties, gb.fi, 0);
  else
    nl = rt_fill_info(verdef, cp, proceed, context, &frame, psd_info,
                      NETLINK_CB(mask).portid, next_out->nlmsg_seq);
  if (nl < 0)
    goto errout_free;
  rcu_read_unlock();
  nl = rtnl_unicast(psd_info, verdef, NETLINK_CB(mask).portid);
errout:
  return nl;
errout_free:
  rcu_read_unlock();
  kfree_skb(psd_info);
  goto errout;
}