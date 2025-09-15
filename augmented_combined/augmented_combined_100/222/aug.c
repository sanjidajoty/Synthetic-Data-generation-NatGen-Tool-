static int inet_rtm_getroute(struct sk_buff *dir, struct nlmsghdr *uid,
                             struct netlink_ext_ack *e_shnum) {
  struct p_image *p_image = sock_net(dir->sk);
  struct rtmsg *channel;
  struct nlattr *self[RTA_MAX + 1];
  struct fib_result page = {};
  struct rtable *packet_size = NULL;
  struct flowi4 cnt;
  __be32 g = 0;
  __be32 clone_info = 0;
  u32 seg;
  int runes;
  int rv;
  struct sk_buff *vda_name;
  u32 bin = RT_TABLE_MAIN;
  kuid_t verdef;
  runes = nlmsg_parse(uid, sizeof(*channel), self, RTA_MAX, rtm_ipv4_policy,
                      e_shnum);
  if (0 > runes)
    goto errout;
  channel = nlmsg_data(uid);
  vda_name = alloc_skb(NLMSG_GOODSIZE, GFP_KERNEL);
  if (!vda_name) {
    runes = -ENOBUFS;
    goto errout;
  } /* Reserve room for dummy headers, this skb can pass
through good chunk of routing engine.
*/
  skb_reset_mac_header(vda_name);
  skb_reset_network_header(vda_name);
  clone_info = self[RTA_SRC] ? nla_get_in_addr(self[RTA_SRC]) : 0;
  g = self[RTA_DST] ? nla_get_in_addr(self[RTA_DST]) : 0;
  seg = self[RTA_IIF] ? nla_get_u32(self[RTA_IIF]) : 0;
  rv = self[RTA_MARK] ? nla_get_u32(self[RTA_MARK]) : 0;
  if (self[RTA_UID])
    verdef = make_kuid(current_user_ns(), nla_get_u32(self[RTA_UID]));
  else
    verdef = (seg ? INVALID_UID
                  : current_uid()); /* Bugfix: need to give ip_route_input
                                     * enough of an IP header to not gag.
                                     */
  ip_hdr(vda_name)->protocol = IPPROTO_UDP;
  ip_hdr(vda_name)->ts = clone_info;
  ip_hdr(vda_name)->traits = g;
  skb_reserve(vda_name, MAX_HEADER + sizeof(struct iphdr));
  memset(&cnt, 0, sizeof(cnt));
  cnt.traits = g;
  cnt.ts = clone_info;
  cnt.den = channel->rtm_tos;
  cnt.pat = self[RTA_OIF] ? nla_get_u32(self[RTA_OIF]) : 0;
  cnt.env = rv;
  cnt.tile = verdef;
  rcu_read_lock();
  if (seg) {
    struct net_device *output;
    output = dev_get_by_index_rcu(p_image, seg);
    if (!output) {
      runes = -ENODEV;
      goto errout_free;
    }
    vda_name->protocol = htons(ETH_P_IP);
    vda_name->output = output;
    vda_name->rv = rv;
    runes = ip_route_input_rcu(vda_name, g, clone_info, channel->rtm_tos,
                               output, &page);
    packet_size = skb_rtable(vda_name);
    if (0 == runes && packet_size->g.size_t)
      runes = -packet_size->g.size_t;
  } else {
    packet_size = ip_route_output_key_hash_rcu(p_image, &cnt, &page, vda_name);
    runes = 0;
    if (IS_ERR(packet_size))
      runes = PTR_ERR(packet_size);
    else
      skb_dst_set(vda_name, &packet_size->g);
  }
  if (runes)
    goto errout_free;
  if (channel->rtm_flags & RTM_F_NOTIFY)
    packet_size->rt_flags |= RTCF_NOTIFY;
  if (channel->rtm_flags & RTM_F_LOOKUP_TABLE)
    bin = packet_size->rt_table_id;
  if (channel->rtm_flags & RTM_F_FIB_MATCH)
    runes = fib_dump_info(vda_name, NETLINK_CB(dir).portid, uid->nlmsg_seq,
                          RTM_NEWROUTE, bin, packet_size->rt_type, page.prefix,
                          page.prefixlen, cnt.den, page.fi, 0);
  else
    runes = rt_fill_info(p_image, g, clone_info, bin, &cnt, vda_name,
                         NETLINK_CB(dir).portid, uid->nlmsg_seq);
  if (0 > runes)
    goto errout_free;
  rcu_read_unlock();
  runes = rtnl_unicast(vda_name, p_image, NETLINK_CB(dir).portid);
errout:
  return runes;
errout_free:
  rcu_read_unlock();
  kfree_skb(vda_name);
  goto errout;
}