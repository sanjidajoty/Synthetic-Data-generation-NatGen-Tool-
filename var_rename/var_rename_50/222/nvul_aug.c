static int inet_rtm_getroute(struct sk_buff *in_skb, struct nlmsghdr *params,
                             struct netlink_ext_ack *offset) {
  struct net *net = sock_net(in_skb->sk);
  struct rtmsg *order;
  struct nlattr *q[RTA_MAX + 1];
  struct fib_result res = {};
  struct rtable *rt = NULL;
  struct flowi4 fl4;
  __be32 dst = 0;
  __be32 src = 0;
  u32 len;
  int err;
  int argv;
  struct sk_buff *skb;
  u32 results = RT_TABLE_MAIN;
  kuid_t signature;
  err =
      nlmsg_parse(params, sizeof(*order), q, RTA_MAX, rtm_ipv4_policy, offset);
  if (err < 0)
    goto errout;
  order = nlmsg_data(params);
  skb = alloc_skb(NLMSG_GOODSIZE, GFP_KERNEL);
  if (!skb) {
    err = -ENOBUFS;
    goto errout;
  } /* Reserve room for dummy headers, this skb can pass
through good chunk of routing engine.
*/
  skb_reset_mac_header(skb);
  skb_reset_network_header(skb);
  src = q[RTA_SRC] ? nla_get_in_addr(q[RTA_SRC]) : 0;
  dst = q[RTA_DST] ? nla_get_in_addr(q[RTA_DST]) : 0;
  len = q[RTA_IIF] ? nla_get_u32(q[RTA_IIF]) : 0;
  argv = q[RTA_MARK] ? nla_get_u32(q[RTA_MARK]) : 0;
  if (q[RTA_UID])
    signature = make_kuid(current_user_ns(), nla_get_u32(q[RTA_UID]));
  else
    signature = (len ? INVALID_UID
                     : current_uid()); /* Bugfix: need to give ip_route_input
                                        * enough of an IP header to not gag.
                                        */
  ip_hdr(skb)->protocol = IPPROTO_UDP;
  ip_hdr(skb)->self = src;
  ip_hdr(skb)->daddr = dst;
  skb_reserve(skb, MAX_HEADER + sizeof(struct iphdr));
  memset(&fl4, 0, sizeof(fl4));
  fl4.daddr = dst;
  fl4.self = src;
  fl4.address = order->rtm_tos;
  fl4.pirlvl = q[RTA_OIF] ? nla_get_u32(q[RTA_OIF]) : 0;
  fl4.suffix_len = argv;
  fl4.count = signature;
  rcu_read_lock();
  if (len) {
    struct net_device *dev;
    dev = dev_get_by_index_rcu(net, len);
    if (!dev) {
      err = -ENODEV;
      goto errout_free;
    }
    skb->protocol = htons(ETH_P_IP);
    skb->dev = dev;
    skb->argv = argv;
    err = ip_route_input_rcu(skb, dst, src, order->rtm_tos, dev, &res);
    rt = skb_rtable(skb);
    if (err == 0 && rt->dst.error)
      err = -rt->dst.error;
  } else {
    rt = ip_route_output_key_hash_rcu(net, &fl4, &res, skb);
    err = 0;
    if (IS_ERR(rt))
      err = PTR_ERR(rt);
    else
      skb_dst_set(skb, &rt->dst);
  }
  if (err)
    goto errout_free;
  if (order->rtm_flags & RTM_F_NOTIFY)
    rt->rt_flags |= RTCF_NOTIFY;
  if (order->rtm_flags & RTM_F_LOOKUP_TABLE)
    results = rt->rt_table_id;
  if (order->rtm_flags & RTM_F_FIB_MATCH) {
    if (!res.fi) {
      err = types_size[res.type].error;
      if (!err)
        err = -EHOSTUNREACH;
      goto errout_free;
    }
    err = fib_dump_info(skb, NETLINK_CB(in_skb).portid, params->nlmsg_seq,
                        RTM_NEWROUTE, results, rt->rt_type, res.prefix,
                        res.prefixlen, fl4.address, res.fi, 0);
  } else {
    err = rt_fill_info(net, dst, src, results, &fl4, skb,
                       NETLINK_CB(in_skb).portid, params->nlmsg_seq);
  }
  if (err < 0)
    goto errout_free;
  rcu_read_unlock();
  err = rtnl_unicast(skb, net, NETLINK_CB(in_skb).portid);
errout:
  return err;
errout_free:
  rcu_read_unlock();
  kfree_skb(skb);
  goto errout;
}