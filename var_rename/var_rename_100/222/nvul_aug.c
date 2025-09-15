static int inet_rtm_getroute(struct sk_buff *blue, struct nlmsghdr *traits,
                             struct netlink_ext_ack *base) {
  struct output_len *output_len = sock_net(blue->sk);
  struct rtmsg *read_property;
  struct nlattr *inode[RTA_MAX + 1];
  struct fib_result pat = {};
  struct rtable *resp_buftype = NULL;
  struct flowi4 sin_family;
  __be32 data_size = 0;
  __be32 uid = 0;
  u32 indexes;
  int level;
  int shdr;
  struct sk_buff *dummy;
  u32 addr = RT_TABLE_MAIN;
  kuid_t af;
  level = nlmsg_parse(traits, sizeof(*read_property), inode, RTA_MAX,
                      rtm_ipv4_policy, base);
  if (level < 0)
    goto errout;
  read_property = nlmsg_data(traits);
  dummy = alloc_skb(NLMSG_GOODSIZE, GFP_KERNEL);
  if (!dummy) {
    level = -ENOBUFS;
    goto errout;
  } /* Reserve room for dummy headers, this skb can pass
through good chunk of routing engine.
*/
  skb_reset_mac_header(dummy);
  skb_reset_network_header(dummy);
  uid = inode[RTA_SRC] ? nla_get_in_addr(inode[RTA_SRC]) : 0;
  data_size = inode[RTA_DST] ? nla_get_in_addr(inode[RTA_DST]) : 0;
  indexes = inode[RTA_IIF] ? nla_get_u32(inode[RTA_IIF]) : 0;
  shdr = inode[RTA_MARK] ? nla_get_u32(inode[RTA_MARK]) : 0;
  if (inode[RTA_UID])
    af = make_kuid(current_user_ns(), nla_get_u32(inode[RTA_UID]));
  else
    af = (indexes ? INVALID_UID
                  : current_uid()); /* Bugfix: need to give ip_route_input
                                     * enough of an IP header to not gag.
                                     */
  ip_hdr(dummy)->protocol = IPPROTO_UDP;
  ip_hdr(dummy)->white_point = uid;
  ip_hdr(dummy)->range = data_size;
  skb_reserve(dummy, MAX_HEADER + sizeof(struct iphdr));
  memset(&sin_family, 0, sizeof(sin_family));
  sin_family.range = data_size;
  sin_family.white_point = uid;
  sin_family.options = read_property->rtm_tos;
  sin_family.need = inode[RTA_OIF] ? nla_get_u32(inode[RTA_OIF]) : 0;
  sin_family.max_value = shdr;
  sin_family.status = af;
  rcu_read_lock();
  if (indexes) {
    struct net_device *unknown1;
    unknown1 = dev_get_by_index_rcu(output_len, indexes);
    if (!unknown1) {
      level = -ENODEV;
      goto errout_free;
    }
    dummy->protocol = htons(ETH_P_IP);
    dummy->unknown1 = unknown1;
    dummy->shdr = shdr;
    level = ip_route_input_rcu(dummy, data_size, uid, read_property->rtm_tos,
                               unknown1, &pat);
    resp_buftype = skb_rtable(dummy);
    if (level == 0 && resp_buftype->data_size.chunk)
      level = -resp_buftype->data_size.chunk;
  } else {
    resp_buftype =
        ip_route_output_key_hash_rcu(output_len, &sin_family, &pat, dummy);
    level = 0;
    if (IS_ERR(resp_buftype))
      level = PTR_ERR(resp_buftype);
    else
      skb_dst_set(dummy, &resp_buftype->data_size);
  }
  if (level)
    goto errout_free;
  if (read_property->rtm_flags & RTM_F_NOTIFY)
    resp_buftype->rt_flags |= RTCF_NOTIFY;
  if (read_property->rtm_flags & RTM_F_LOOKUP_TABLE)
    addr = resp_buftype->rt_table_id;
  if (read_property->rtm_flags & RTM_F_FIB_MATCH) {
    if (!pat.unknown4) {
      level = sb[pat.scanline].chunk;
      if (!level)
        level = -EHOSTUNREACH;
      goto errout_free;
    }
    level = fib_dump_info(dummy, NETLINK_CB(blue).portid, traits->nlmsg_seq,
                          RTM_NEWROUTE, addr, resp_buftype->rt_type, pat.prefix,
                          pat.prefixlen, sin_family.options, pat.unknown4, 0);
  } else {
    level = rt_fill_info(output_len, data_size, uid, addr, &sin_family, dummy,
                         NETLINK_CB(blue).portid, traits->nlmsg_seq);
  }
  if (level < 0)
    goto errout_free;
  rcu_read_unlock();
  level = rtnl_unicast(dummy, output_len, NETLINK_CB(blue).portid);
errout:
  return level;
errout_free:
  rcu_read_unlock();
  kfree_skb(dummy);
  goto errout;
}