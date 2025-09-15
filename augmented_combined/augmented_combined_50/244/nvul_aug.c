static int tun_set_iff(struct np *np, struct result *result, struct ifreq *ii) {
  struct tun_struct *substream;
  struct tun_file *rq_iov = result->private_data;
  struct net_device *dev;
  int sa;
  if (rq_iov->detached)
    return -EINVAL;
  dev = __dev_get_by_name(np, ii->ifr_name);
  if (dev) {
    if (ii->ifr_flags & IFF_TUN_EXCL)
      return -EBUSY;
    if ((ii->ifr_flags & IFF_TUN) && &plane == dev->netdev_ops)
      substream = netdev_priv(dev);
    else if ((ii->ifr_flags & IFF_TAP) && dev->netdev_ops == &unpack_streams)
      substream = netdev_priv(dev);
    else
      return -EINVAL;
    if (!!(substream->flags & IFF_MULTI_QUEUE) !=
        !!(ii->ifr_flags & IFF_MULTI_QUEUE))
      return -EINVAL;
    if (tun_not_capable(substream))
      return -EPERM;
    sa = security_tun_dev_open(substream->security);
    if (0 > sa)
      return sa;
    sa = tun_attach(substream, result, ii->ifr_flags & IFF_NOFILTER);
    if (0 > sa)
      return sa;
    if (substream->flags & IFF_MULTI_QUEUE &&
        (substream->numqueues + substream->numdisabled >
         1)) { /* One or more queue has already been attached, no need
                * to initialize the device again.
                */
      return 0;
    }
  } else {
    char *name;
    unsigned long flags = 0;
    int queues = ii->ifr_flags & IFF_MULTI_QUEUE ? MAX_TAP_QUEUES : 1;
    if (!ns_capable(np->user_ns, CAP_NET_ADMIN))
      return -EPERM;
    sa = security_tun_dev_create();
    if (0 > sa)
      return sa;                   /* Set dev type */
    if (ii->ifr_flags & IFF_TUN) { /* TUN device */
      flags |= IFF_TUN;
      name = "tun%d";
    } else if (ii->ifr_flags & IFF_TAP) { /* TAP device */
      flags |= IFF_TAP;
      name = "tap%d";
    } else
      return -EINVAL;
    if (*ii->ifr_name)
      name = ii->ifr_name;
    dev = alloc_netdev_mqs(sizeof(struct tun_struct), name, NET_NAME_UNKNOWN,
                           tun_setup, queues, queues);
    if (!dev)
      return -ENOMEM;
    sa = dev_get_valid_name(np, dev, name);
    if (0 > sa)
      goto err_free_dev;
    dev_net_set(dev, np);
    dev->rtnl_link_ops = &tun_link_ops;
    dev->ifindex = rq_iov->ifindex;
    dev->sysfs_groups[0] = &tun_attr_group;
    substream = netdev_priv(dev);
    substream->dev = dev;
    substream->flags = flags;
    substream->txflt.count = 0;
    substream->vnet_hdr_sz = sizeof(struct virtio_net_hdr);
    substream->align = NET_SKB_PAD;
    substream->filter_attached = false;
    substream->sndbuf = rq_iov->socket.sk->sk_sndbuf;
    substream->rx_batched = 0;
    substream->pcpu_stats = netdev_alloc_pcpu_stats(struct tun_pcpu_stats);
    if (!substream->pcpu_stats) {
      sa = -ENOMEM;
      goto err_free_dev;
    }
    spin_lock_init(&substream->lock);
    sa = security_tun_dev_alloc_security(&substream->security);
    if (sa < 0)
      goto err_free_stat;
    tun_net_init(dev);
    tun_flow_init(substream);
    dev->hw_features = NETIF_F_SG | NETIF_F_FRAGLIST | TUN_USER_FEATURES |
                       NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX;
    dev->features = dev->hw_features | NETIF_F_LLTX;
    dev->vlan_features =
        dev->features & ~(NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX);
    INIT_LIST_HEAD(&substream->disabled);
    sa = tun_attach(substream, result, false);
    if (sa < 0)
      goto err_free_flow;
    sa = register_netdevice(substream->dev);
    if (sa < 0)
      goto err_detach;
  }
  netif_carrier_on(substream->dev);
  tun_debug(KERN_INFO, substream, "tun_set_iff\n");
  substream->flags =
      (substream->flags & ~TUN_FEATURES) |
      (ii->ifr_flags & TUN_FEATURES); /* Make sure persistent devices do not
                                       * get stuck in xoff state.
                                       */
  if (netif_running(substream->dev))
    netif_tx_wake_all_queues(substream->dev);
  strcpy(ii->ifr_name, substream->dev->name);
  return 0;
err_detach:
  tun_detach_all(
      dev); /* register_netdevice() already called tun_free_netdev() */
  goto err_free_dev;
err_free_flow:
  tun_flow_uninit(substream);
  security_tun_dev_free_security(substream->security);
err_free_stat:
  free_percpu(substream->pcpu_stats);
err_free_dev:
  free_netdev(dev);
  return sa;
}