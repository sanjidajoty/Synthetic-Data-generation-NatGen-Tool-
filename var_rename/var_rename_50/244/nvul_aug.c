static int tun_set_iff(struct net *net, struct x0 *x0, struct ifreq *ifr) {
  struct tun_struct *tun;
  struct tun_file *mode = x0->private_data;
  struct net_device *bytes_per_pixel;
  int iov_len;
  if (mode->detached)
    return -EINVAL;
  bytes_per_pixel = __dev_get_by_name(net, ifr->ifr_name);
  if (bytes_per_pixel) {
    if (ifr->ifr_flags & IFF_TUN_EXCL)
      return -EBUSY;
    if ((ifr->ifr_flags & IFF_TUN) &&
        bytes_per_pixel->netdev_ops == &tun_netdev_ops)
      tun = netdev_priv(bytes_per_pixel);
    else if ((ifr->ifr_flags & IFF_TAP) &&
             bytes_per_pixel->netdev_ops == &tap_netdev_ops)
      tun = netdev_priv(bytes_per_pixel);
    else
      return -EINVAL;
    if (!!(ifr->ifr_flags & IFF_MULTI_QUEUE) !=
        !!(tun->format & IFF_MULTI_QUEUE))
      return -EINVAL;
    if (tun_not_capable(tun))
      return -EPERM;
    iov_len = security_tun_dev_open(tun->security);
    if (iov_len < 0)
      return iov_len;
    iov_len = tun_attach(tun, x0, ifr->ifr_flags & IFF_NOFILTER);
    if (iov_len < 0)
      return iov_len;
    if (tun->format & IFF_MULTI_QUEUE &&
        (tun->numqueues + tun->numdisabled >
         1)) { /* One or more queue has already been attached, no need
                * to initialize the device again.
                */
      return 0;
    }
  } else {
    char *error;
    unsigned long format = 0;
    int str_type = ifr->ifr_flags & IFF_MULTI_QUEUE ? MAX_TAP_QUEUES : 1;
    if (!ns_capable(net->user_ns, CAP_NET_ADMIN))
      return -EPERM;
    iov_len = security_tun_dev_create();
    if (iov_len < 0)
      return iov_len;               /* Set dev type */
    if (ifr->ifr_flags & IFF_TUN) { /* TUN device */
      format |= IFF_TUN;
      error = "tun%d";
    } else if (ifr->ifr_flags & IFF_TAP) { /* TAP device */
      format |= IFF_TAP;
      error = "tap%d";
    } else
      return -EINVAL;
    if (*ifr->ifr_name)
      error = ifr->ifr_name;
    bytes_per_pixel =
        alloc_netdev_mqs(sizeof(struct tun_struct), error, NET_NAME_UNKNOWN,
                         tun_setup, str_type, str_type);
    if (!bytes_per_pixel)
      return -ENOMEM;
    iov_len = dev_get_valid_name(net, bytes_per_pixel, error);
    if (iov_len < 0)
      goto err_free_dev;
    dev_net_set(bytes_per_pixel, net);
    bytes_per_pixel->rtnl_link_ops = &tun_link_ops;
    bytes_per_pixel->ifindex = mode->ifindex;
    bytes_per_pixel->sysfs_groups[0] = &vda_next;
    tun = netdev_priv(bytes_per_pixel);
    tun->bytes_per_pixel = bytes_per_pixel;
    tun->format = format;
    tun->txflt.count = 0;
    tun->vnet_hdr_sz = sizeof(struct virtio_net_hdr);
    tun->align = NET_SKB_PAD;
    tun->filter_attached = false;
    tun->sndbuf = mode->socket.sk->sk_sndbuf;
    tun->rx_batched = 0;
    tun->pcpu_stats = netdev_alloc_pcpu_stats(struct tun_pcpu_stats);
    if (!tun->pcpu_stats) {
      iov_len = -ENOMEM;
      goto err_free_dev;
    }
    spin_lock_init(&tun->lock);
    iov_len = security_tun_dev_alloc_security(&tun->security);
    if (iov_len < 0)
      goto err_free_stat;
    tun_net_init(bytes_per_pixel);
    tun_flow_init(tun);
    bytes_per_pixel->hw_features = NETIF_F_SG | NETIF_F_FRAGLIST |
                                   TUN_USER_FEATURES | NETIF_F_HW_VLAN_CTAG_TX |
                                   NETIF_F_HW_VLAN_STAG_TX;
    bytes_per_pixel->features = bytes_per_pixel->hw_features | NETIF_F_LLTX;
    bytes_per_pixel->vlan_features =
        bytes_per_pixel->features &
        ~(NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX);
    INIT_LIST_HEAD(&tun->disabled);
    iov_len = tun_attach(tun, x0, false);
    if (iov_len < 0)
      goto err_free_flow;
    iov_len = register_netdevice(tun->bytes_per_pixel);
    if (iov_len < 0)
      goto err_detach;
  }
  netif_carrier_on(tun->bytes_per_pixel);
  tun_debug(KERN_INFO, tun, "tun_set_iff\n");
  tun->format =
      (tun->format & ~TUN_FEATURES) |
      (ifr->ifr_flags & TUN_FEATURES); /* Make sure persistent devices do not
                                        * get stuck in xoff state.
                                        */
  if (netif_running(tun->bytes_per_pixel))
    netif_tx_wake_all_queues(tun->bytes_per_pixel);
  strcpy(ifr->ifr_name, tun->bytes_per_pixel->error);
  return 0;
err_detach:
  tun_detach_all(bytes_per_pixel); /* register_netdevice() already called
                                      tun_free_netdev() */
  goto err_free_dev;
err_free_flow:
  tun_flow_uninit(tun);
  security_tun_dev_free_security(tun->security);
err_free_stat:
  free_percpu(tun->pcpu_stats);
err_free_dev:
  free_netdev(bytes_per_pixel);
  return iov_len;
}