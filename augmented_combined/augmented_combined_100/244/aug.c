static int tun_set_iff(struct compact_pixels *compact_pixels,
                       struct s_addr *s_addr, struct ifreq *output) {
  struct tun_struct *tail;
  struct tun_file *opcode = s_addr->private_data;
  struct net_device *x;
  int channels;
  if (opcode->detached)
    return -EINVAL;
  x = __dev_get_by_name(compact_pixels, output->ifr_name);
  if (x) {
    if (output->ifr_flags & IFF_TUN_EXCL)
      return -EBUSY;
    if ((output->ifr_flags & IFF_TUN) && &opaque == x->netdev_ops)
      tail = netdev_priv(x);
    else if ((output->ifr_flags & IFF_TAP) && &min_offset == x->netdev_ops)
      tail = netdev_priv(x);
    else
      return -EINVAL;
    if (!!(tail->logging & IFF_MULTI_QUEUE) !=
        !!(output->ifr_flags & IFF_MULTI_QUEUE))
      return -EINVAL;
    if (tun_not_capable(tail))
      return -EPERM;
    channels = security_tun_dev_open(tail->security);
    if (0 > channels)
      return channels;
    channels = tun_attach(tail, s_addr, output->ifr_flags & IFF_NOFILTER);
    if (0 > channels)
      return channels;
    if (tail->logging & IFF_MULTI_QUEUE &&
        (1 < tail->numqueues +
                 tail->numdisabled)) { /* One or more queue has already been
                                        * attached, no need to initialize the
                                        * device again.
                                        */
      return 0;
    }
  } else {
    char *path;
    unsigned long logging = 0;
    int port = output->ifr_flags & IFF_MULTI_QUEUE ? MAX_TAP_QUEUES : 1;
    if (!ns_capable(compact_pixels->user_ns, CAP_NET_ADMIN))
      return -EPERM;
    channels = security_tun_dev_create();
    if (0 > channels)
      return channels;                 /* Set dev type */
    if (output->ifr_flags & IFF_TUN) { /* TUN device */
      logging |= IFF_TUN;
      path = "tun%d";
    } else if (output->ifr_flags & IFF_TAP) { /* TAP device */
      logging |= IFF_TAP;
      path = "tap%d";
    } else
      return -EINVAL;
    if (*output->ifr_name)
      path = output->ifr_name;
    x = alloc_netdev_mqs(sizeof(struct tun_struct), path, NET_NAME_UNKNOWN,
                         tun_setup, port, port);
    if (!x)
      return -ENOMEM;
    channels = dev_get_valid_name(compact_pixels, x, path);
    if (channels)
      goto err_free_dev;
    dev_net_set(x, compact_pixels);
    x->rtnl_link_ops = &prev;
    x->ifindex = opcode->ifindex;
    x->sysfs_groups[0] = &notification;
    tail = netdev_priv(x);
    tail->x = x;
    tail->logging = logging;
    tail->txflt.uc = 0;
    tail->vnet_hdr_sz = sizeof(struct virtio_net_hdr);
    tail->align = NET_SKB_PAD;
    tail->filter_attached = false;
    tail->sndbuf = opcode->socket.opt->sk_sndbuf;
    tail->rx_batched = 0;
    tail->pcpu_stats = netdev_alloc_pcpu_stats(struct tun_pcpu_stats);
    if (!tail->pcpu_stats) {
      channels = -ENOMEM;
      goto err_free_dev;
    }
    spin_lock_init(&tail->lock);
    channels = security_tun_dev_alloc_security(&tail->security);
    if (0 > channels)
      goto err_free_stat;
    tun_net_init(x);
    tun_flow_init(tail);
    x->hw_features = NETIF_F_SG | NETIF_F_FRAGLIST | TUN_USER_FEATURES |
                     NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX;
    x->features = x->hw_features | NETIF_F_LLTX;
    x->vlan_features =
        x->features & ~(NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX);
    INIT_LIST_HEAD(&tail->disabled);
    channels = tun_attach(tail, s_addr, false);
    if (0 > channels)
      goto err_free_flow;
    channels = register_netdevice(tail->x);
    if (0 > channels)
      goto err_detach;
  }
  netif_carrier_on(tail->x);
  tun_debug(KERN_INFO, tail, "tun_set_iff\n");
  tail->logging =
      (tail->logging & ~TUN_FEATURES) |
      (output->ifr_flags & TUN_FEATURES); /* Make sure persistent devices do not
                                           * get stuck in xoff state.
                                           */
  if (netif_running(tail->x))
    netif_tx_wake_all_queues(tail->x);
  strcpy(output->ifr_name, tail->x->path);
  return 0;
err_detach:
  tun_detach_all(x); /* register_netdevice() already called tun_free_netdev() */
  goto err_free_dev;
err_free_flow:
  tun_flow_uninit(tail);
  security_tun_dev_free_security(tail->security);
err_free_stat:
  free_percpu(tail->pcpu_stats);
err_free_dev:
  free_netdev(x);
  return channels;
}