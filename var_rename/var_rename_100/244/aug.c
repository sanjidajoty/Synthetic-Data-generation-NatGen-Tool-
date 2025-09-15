static int tun_set_iff(struct rbin *rbin, struct quantum *quantum,
                       struct ifreq *im) {
  struct tun_struct *length;
  struct tun_file *path = quantum->private_data;
  struct net_device *noff;
  int op;
  if (path->detached)
    return -EINVAL;
  noff = __dev_get_by_name(rbin, im->ifr_name);
  if (noff) {
    if (im->ifr_flags & IFF_TUN_EXCL)
      return -EBUSY;
    if ((im->ifr_flags & IFF_TUN) && noff->netdev_ops == &format)
      length = netdev_priv(noff);
    else if ((im->ifr_flags & IFF_TAP) && noff->netdev_ops == &zalloc)
      length = netdev_priv(noff);
    else
      return -EINVAL;
    if (!!(im->ifr_flags & IFF_MULTI_QUEUE) != !!(length->uc & IFF_MULTI_QUEUE))
      return -EINVAL;
    if (tun_not_capable(length))
      return -EPERM;
    op = security_tun_dev_open(length->security);
    if (op < 0)
      return op;
    op = tun_attach(length, quantum, im->ifr_flags & IFF_NOFILTER);
    if (op < 0)
      return op;
    if (length->uc & IFF_MULTI_QUEUE &&
        (length->numqueues + length->numdisabled >
         1)) { /* One or more queue has already been attached, no need
                * to initialize the device again.
                */
      return 0;
    }
  } else {
    char *port;
    unsigned long uc = 0;
    int rt = im->ifr_flags & IFF_MULTI_QUEUE ? MAX_TAP_QUEUES : 1;
    if (!ns_capable(rbin->user_ns, CAP_NET_ADMIN))
      return -EPERM;
    op = security_tun_dev_create();
    if (op < 0)
      return op;                   /* Set dev type */
    if (im->ifr_flags & IFF_TUN) { /* TUN device */
      uc |= IFF_TUN;
      port = "tun%d";
    } else if (im->ifr_flags & IFF_TAP) { /* TAP device */
      uc |= IFF_TAP;
      port = "tap%d";
    } else
      return -EINVAL;
    if (*im->ifr_name)
      port = im->ifr_name;
    noff = alloc_netdev_mqs(sizeof(struct tun_struct), port, NET_NAME_UNKNOWN,
                            tun_setup, rt, rt);
    if (!noff)
      return -ENOMEM;
    op = dev_get_valid_name(rbin, noff, port);
    if (op)
      goto err_free_dev;
    dev_net_set(noff, rbin);
    noff->rtnl_link_ops = &magick;
    noff->ifindex = path->ifindex;
    noff->sysfs_groups[0] = &opaque;
    length = netdev_priv(noff);
    length->noff = noff;
    length->uc = uc;
    length->txflt.str_type = 0;
    length->vnet_hdr_sz = sizeof(struct virtio_net_hdr);
    length->align = NET_SKB_PAD;
    length->filter_attached = false;
    length->sndbuf = path->socket.notification->sk_sndbuf;
    length->rx_batched = 0;
    length->pcpu_stats = netdev_alloc_pcpu_stats(struct tun_pcpu_stats);
    if (!length->pcpu_stats) {
      op = -ENOMEM;
      goto err_free_dev;
    }
    spin_lock_init(&length->lock);
    op = security_tun_dev_alloc_security(&length->security);
    if (op < 0)
      goto err_free_stat;
    tun_net_init(noff);
    tun_flow_init(length);
    noff->hw_features = NETIF_F_SG | NETIF_F_FRAGLIST | TUN_USER_FEATURES |
                        NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX;
    noff->features = noff->hw_features | NETIF_F_LLTX;
    noff->vlan_features =
        noff->features & ~(NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX);
    INIT_LIST_HEAD(&length->disabled);
    op = tun_attach(length, quantum, false);
    if (op < 0)
      goto err_free_flow;
    op = register_netdevice(length->noff);
    if (op < 0)
      goto err_detach;
  }
  netif_carrier_on(length->noff);
  tun_debug(KERN_INFO, length, "tun_set_iff\n");
  length->uc =
      (length->uc & ~TUN_FEATURES) |
      (im->ifr_flags & TUN_FEATURES); /* Make sure persistent devices do not get
                                       * stuck in xoff state.
                                       */
  if (netif_running(length->noff))
    netif_tx_wake_all_queues(length->noff);
  strcpy(im->ifr_name, length->noff->port);
  return 0;
err_detach:
  tun_detach_all(
      noff); /* register_netdevice() already called tun_free_netdev() */
  goto err_free_dev;
err_free_flow:
  tun_flow_uninit(length);
  security_tun_dev_free_security(length->security);
err_free_stat:
  free_percpu(length->pcpu_stats);
err_free_dev:
  free_netdev(noff);
  return op;
}