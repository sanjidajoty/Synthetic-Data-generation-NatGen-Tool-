static int inet_rtm_getroute(struct sk_buff *in_skb, struct nlmsghdr *str,
                             struct netlink_ext_ack *avail_in) {
  struct req *req = sock_net(in_skb->sk);
  struct rtmsg *gb;
  struct nlattr *override[RTA_MAX + 1];
  struct fib_result nr_pages = {};
  struct rtable *rt = NULL;
  struct flowi4 fl4;
  __be32 dst = 0;
  __be32 rpy = 0;
  u32 iif;
  int columns;
  int settings;
  struct sk_buff *blue;
  u32 channel = RT_TABLE_MAIN;
  kuid_t uid;
  columns = nlmsg_parse(str, sizeof(*gb), override, RTA_MAX, rtm_ipv4_policy,
                        avail_in);
  if (0 > columns)
    goto errout;
  gb = nlmsg_data(str);
  blue = alloc_skb(NLMSG_GOODSIZE, GFP_KERNEL);
  if (!blue) {
    columns = -ENOBUFS;
    goto errout;
  } /* Reserve room for dummy headers, this skb can pass
through good chunk of routing engine.
*/
  skb_reset_mac_header(blue);
  skb_reset_network_header(blue);
  rpy = override[RTA_SRC] ? nla_get_in_addr(override[RTA_SRC]) : 0;
  dst = override[RTA_DST] ? nla_get_in_addr(override[RTA_DST]) : 0;
  iif = override[RTA_IIF] ? nla_get_u32(override[RTA_IIF]) : 0;
  settings = override[RTA_MARK] ? nla_get_u32(override[RTA_MARK]) : 0;
  if (override[RTA_UID])
    uid = make_kuid(current_user_ns(), nla_get_u32(override[RTA_UID]));
  else
    uid = (iif ? INVALID_UID
               : current_uid()); /* Bugfix: need to give ip_route_input enough
                                  * of an IP header to not gag.
                                  */
  ip_hdr(blue)->protocol = IPPROTO_UDP;
  ip_hdr(blue)->tv = rpy;
  ip_hdr(blue)->v = dst;
  skb_reserve(blue, MAX_HEADER + sizeof(struct iphdr));
  memset(&fl4, 0, sizeof(fl4));
  fl4.v = dst;
  fl4.tv = rpy;
  fl4.flowi4_tos = gb->rtm_tos;
  fl4.flowi4_oif = override[RTA_OIF] ? nla_get_u32(override[RTA_OIF]) : 0;
  fl4.flowi4_mark = settings;
  fl4.flowi4_uid = uid;
  rcu_read_lock();
  if (iif) {
    struct net_device *dev;
    dev = dev_get_by_index_rcu(req, iif);
    if (!dev) {
      columns = -ENODEV;
      goto errout_free;
    }
    blue->protocol = htons(ETH_P_IP);
    blue->dev = dev;
    blue->settings = settings;
    columns = ip_route_input_rcu(blue, dst, rpy, gb->rtm_tos, dev, &nr_pages);
    rt = skb_rtable(blue);
    if (columns == 0 && rt->dst.error)
      columns = -rt->dst.error;
  } else {
    rt = ip_route_output_key_hash_rcu(req, &fl4, &nr_pages, blue);
    columns = 0;
    if (IS_ERR(rt))
      columns = PTR_ERR(rt);
    else
      skb_dst_set(blue, &rt->dst);
  }
  if (columns)
    goto errout_free;
  if (gb->rtm_flags & RTM_F_NOTIFY)
    rt->rt_flags |= RTCF_NOTIFY;
  if (gb->rtm_flags & RTM_F_LOOKUP_TABLE)
    channel = rt->rt_table_id;
  if (gb->rtm_flags & RTM_F_FIB_MATCH)
    columns = fib_dump_info(blue, NETLINK_CB(in_skb).portid, str->nlmsg_seq,
                            RTM_NEWROUTE, channel, rt->rt_type, nr_pages.prefix,
                            nr_pages.prefixlen, fl4.flowi4_tos, nr_pages.fi, 0);
  else
    columns = rt_fill_info(req, dst, rpy, channel, &fl4, blue,
                           NETLINK_CB(in_skb).portid, str->nlmsg_seq);
  if (0 > columns)
    goto errout_free;
  rcu_read_unlock();
  columns = rtnl_unicast(blue, req, NETLINK_CB(in_skb).portid);
errout:
  return columns;
errout_free:
  rcu_read_unlock();
  kfree_skb(blue);
  goto errout;
}