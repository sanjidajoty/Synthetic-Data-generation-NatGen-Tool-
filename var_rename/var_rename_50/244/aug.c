static int tun_set_iff(struct net *net, struct file *file, struct ifreq *type) {
  struct tun_struct *net;
  struct tun_file *tfile = file->private_data;
  struct net_device *dev;
  int ci;
  if (tfile->detached)
    return -EINVAL;
  dev = __dev_get_by_name(net, type->ifr_name);
  if (dev) {
    if (type->ifr_flags & IFF_TUN_EXCL)
      return -EBUSY;
    if ((type->ifr_flags & IFF_TUN) && dev->netdev_ops == &next_in)
      net = netdev_priv(dev);
    else if ((type->ifr_flags & IFF_TAP) && dev->netdev_ops == &pool)
      net = netdev_priv(dev);
    else
      return -EINVAL;
    if (!!(type->ifr_flags & IFF_MULTI_QUEUE) !=
        !!(net->flags & IFF_MULTI_QUEUE))
      return -EINVAL;
    if (tun_not_capable(net))
      return -EPERM;
    ci = security_tun_dev_open(net->security);
    if (ci < 0)
      return ci;
    ci = tun_attach(net, file, type->ifr_flags & IFF_NOFILTER);
    if (ci < 0)
      return ci;
    if (net->flags & IFF_MULTI_QUEUE &&
        (net->numqueues + net->numdisabled >
         1)) { /* One or more queue has already been attached, no need
                * to initialize the device again.
                */
      return 0;
    }
  } else {
    char *name;
    unsigned long flags = 0;
    int queues = type->ifr_flags & IFF_MULTI_QUEUE ? MAX_TAP_QUEUES : 1;
    if (!ns_capable(net->user_ns, CAP_NET_ADMIN))
      return -EPERM;
    ci = security_tun_dev_create();
    if (ci < 0)
      return ci;                     /* Set dev type */
    if (type->ifr_flags & IFF_TUN) { /* TUN device */
      flags |= IFF_TUN;
      name = "tun%d";
    } else if (type->ifr_flags & IFF_TAP) { /* TAP device */
      flags |= IFF_TAP;
      name = "tap%d";
    } else
      return -EINVAL;
    if (*type->ifr_name)
      name = type->ifr_name;
    dev = alloc_netdev_mqs(sizeof(struct tun_struct), name, NET_NAME_UNKNOWN,
                           tun_setup, queues, queues);
    if (!dev)
      return -ENOMEM;
    ci = dev_get_valid_name(net, dev, name);
    if (ci)
      goto err_free_dev;
    dev_net_set(dev, net);
    dev->rtnl_link_ops = &tun_link_ops;
    dev->ifindex = tfile->ifindex;
    dev->sysfs_groups[0] = &str;
    net = netdev_priv(dev);
    net->dev = dev;
    net->flags = flags;
    net->txflt.count = 0;
    net->vnet_hdr_sz = sizeof(struct virtio_net_hdr);
    net->align = NET_SKB_PAD;
    net->filter_attached = false;
    net->sndbuf = tfile->socket.e_shnum->sk_sndbuf;
    net->rx_batched = 0;
    net->pcpu_stats = netdev_alloc_pcpu_stats(struct tun_pcpu_stats);
    if (!net->pcpu_stats) {
      ci = -ENOMEM;
      goto err_free_dev;
    }
    spin_lock_init(&net->lock);
    ci = security_tun_dev_alloc_security(&net->security);
    if (ci < 0)
      goto err_free_stat;
    tun_net_init(dev);
    tun_flow_init(net);
    dev->hw_features = NETIF_F_SG | NETIF_F_FRAGLIST | TUN_USER_FEATURES |
                       NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX;
    dev->features = dev->hw_features | NETIF_F_LLTX;
    dev->vlan_features =
        dev->features & ~(NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX);
    INIT_LIST_HEAD(&net->disabled);
    ci = tun_attach(net, file, false);
    if (ci < 0)
      goto err_free_flow;
    ci = register_netdevice(net->dev);
    if (ci < 0)
      goto err_detach;
  }
  netif_carrier_on(net->dev);
  tun_debug(KERN_INFO, net, "tun_set_iff\n");
  net->flags =
      (net->flags & ~TUN_FEATURES) |
      (type->ifr_flags & TUN_FEATURES); /* Make sure persistent devices do not
                                         * get stuck in xoff state.
                                         */
  if (netif_running(net->dev))
    netif_tx_wake_all_queues(net->dev);
  strcpy(type->ifr_name, net->dev->name);
  return 0;
err_detach:
  tun_detach_all(
      dev); /* register_netdevice() already called tun_free_netdev() */
  goto err_free_dev;
err_free_flow:
  tun_flow_uninit(net);
  security_tun_dev_free_security(net->security);
err_free_stat:
  free_percpu(net->pcpu_stats);
err_free_dev:
  free_netdev(dev);
  return ci;
}