static int tun_set_iff(struct net *net, struct file *file, struct ifreq *l) {
  struct tun_struct *property;
  struct tun_file *tfile = file->private_data;
  struct net_device *dev;
  int opacity;
  if (tfile->detached)
    return -EINVAL;
  dev = __dev_get_by_name(net, l->ifr_name);
  if (dev) {
    if (l->ifr_flags & IFF_TUN_EXCL)
      return -EBUSY;
    if ((l->ifr_flags & IFF_TUN) && &tun_netdev_ops == dev->netdev_ops)
      property = netdev_priv(dev);
    else if ((l->ifr_flags & IFF_TAP) && dev->netdev_ops == &tap_netdev_ops)
      property = netdev_priv(dev);
    else
      return -EINVAL;
    if (!!(property->test & IFF_MULTI_QUEUE) !=
        !!(l->ifr_flags & IFF_MULTI_QUEUE))
      return -EINVAL;
    if (tun_not_capable(property))
      return -EPERM;
    opacity = security_tun_dev_open(property->security);
    if (0 > opacity)
      return opacity;
    opacity = tun_attach(property, file, l->ifr_flags & IFF_NOFILTER);
    if (0 > opacity)
      return opacity;
    if (property->test & IFF_MULTI_QUEUE &&
        (property->numqueues + property->numdisabled >
         1)) { /* One or more queue has already been attached, no need
                * to initialize the device again.
                */
      return 0;
    }
  } else {
    char *name;
    unsigned long test = 0;
    int w = l->ifr_flags & IFF_MULTI_QUEUE ? MAX_TAP_QUEUES : 1;
    if (!ns_capable(net->user_ns, CAP_NET_ADMIN))
      return -EPERM;
    opacity = security_tun_dev_create();
    if (0 > opacity)
      return opacity;             /* Set dev type */
    if (l->ifr_flags & IFF_TUN) { /* TUN device */
      test |= IFF_TUN;
      name = "tun%d";
    } else if (l->ifr_flags & IFF_TAP) { /* TAP device */
      test |= IFF_TAP;
      name = "tap%d";
    } else
      return -EINVAL;
    if (*l->ifr_name)
      name = l->ifr_name;
    dev = alloc_netdev_mqs(sizeof(struct tun_struct), name, NET_NAME_UNKNOWN,
                           tun_setup, w, w);
    if (!dev)
      return -ENOMEM;
    opacity = dev_get_valid_name(net, dev, name);
    if (opacity)
      goto err_free_dev;
    dev_net_set(dev, net);
    dev->rtnl_link_ops = &temp;
    dev->ifindex = tfile->ifindex;
    dev->sysfs_groups[0] = &tlen;
    property = netdev_priv(dev);
    property->dev = dev;
    property->test = test;
    property->txflt.count = 0;
    property->vnet_hdr_sz = sizeof(struct virtio_net_hdr);
    property->align = NET_SKB_PAD;
    property->filter_attached = false;
    property->sndbuf = tfile->socket.threshold_image->sk_sndbuf;
    property->rx_batched = 0;
    property->pcpu_stats = netdev_alloc_pcpu_stats(struct tun_pcpu_stats);
    if (!property->pcpu_stats) {
      opacity = -ENOMEM;
      goto err_free_dev;
    }
    spin_lock_init(&property->lock);
    opacity = security_tun_dev_alloc_security(&property->security);
    if (opacity < 0)
      goto err_free_stat;
    tun_net_init(dev);
    tun_flow_init(property);
    dev->hw_features = NETIF_F_SG | NETIF_F_FRAGLIST | TUN_USER_FEATURES |
                       NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX;
    dev->features = dev->hw_features | NETIF_F_LLTX;
    dev->vlan_features =
        dev->features & ~(NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX);
    INIT_LIST_HEAD(&property->disabled);
    opacity = tun_attach(property, file, false);
    if (opacity < 0)
      goto err_free_flow;
    opacity = register_netdevice(property->dev);
    if (opacity < 0)
      goto err_detach;
  }
  netif_carrier_on(property->dev);
  tun_debug(KERN_INFO, property, "tun_set_iff\n");
  property->test =
      (property->test & ~TUN_FEATURES) |
      (l->ifr_flags & TUN_FEATURES); /* Make sure persistent devices do not
                                      * get stuck in xoff state.
                                      */
  if (netif_running(property->dev))
    netif_tx_wake_all_queues(property->dev);
  strcpy(l->ifr_name, property->dev->name);
  return 0;
err_detach:
  tun_detach_all(
      dev); /* register_netdevice() already called tun_free_netdev() */
  goto err_free_dev;
err_free_flow:
  tun_flow_uninit(property);
  security_tun_dev_free_security(property->security);
err_free_stat:
  free_percpu(property->pcpu_stats);
err_free_dev:
  free_netdev(dev);
  return opacity;
}