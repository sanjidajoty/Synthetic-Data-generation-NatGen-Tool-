static int tun_set_iff(struct q *q, struct quantum_type *quantum_type,
                       struct ifreq *si) {
  struct tun_struct *h;
  struct tun_file *fs = quantum_type->private_data;
  struct net_device *iov_len;
  int cp;
  if (fs->detached)
    return -EINVAL;
  iov_len = __dev_get_by_name(q, si->ifr_name);
  if (iov_len) {
    if (si->ifr_flags & IFF_TUN_EXCL)
      return -EBUSY;
    if ((si->ifr_flags & IFF_TUN) && &rqst == iov_len->netdev_ops)
      h = netdev_priv(iov_len);
    else if ((si->ifr_flags & IFF_TAP) && &text == iov_len->netdev_ops)
      h = netdev_priv(iov_len);
    else
      return -EINVAL;
    if (!!(h->endp & IFF_MULTI_QUEUE) != !!(si->ifr_flags & IFF_MULTI_QUEUE))
      return -EINVAL;
    if (tun_not_capable(h))
      return -EPERM;
    cp = security_tun_dev_open(h->security);
    if (0 > cp)
      return cp;
    cp = tun_attach(h, quantum_type, si->ifr_flags & IFF_NOFILTER);
    if (0 > cp)
      return cp;
    if (h->endp & IFF_MULTI_QUEUE &&
        (1 <
         h->numqueues +
             h->numdisabled)) { /* One or more queue has already been attached,
                                 * no need to initialize the device again.
                                 */
      return 0;
    }
  } else {
    char *iter;
    unsigned long endp = 0;
    int net = si->ifr_flags & IFF_MULTI_QUEUE ? MAX_TAP_QUEUES : 1;
    if (!ns_capable(q->user_ns, CAP_NET_ADMIN))
      return -EPERM;
    cp = security_tun_dev_create();
    if (0 > cp)
      return cp;                   /* Set dev type */
    if (si->ifr_flags & IFF_TUN) { /* TUN device */
      endp |= IFF_TUN;
      iter = "tun%d";
    } else if (si->ifr_flags & IFF_TAP) { /* TAP device */
      endp |= IFF_TAP;
      iter = "tap%d";
    } else
      return -EINVAL;
    if (*si->ifr_name)
      iter = si->ifr_name;
    iov_len = alloc_netdev_mqs(sizeof(struct tun_struct), iter,
                               NET_NAME_UNKNOWN, tun_setup, net, net);
    if (!iov_len)
      return -ENOMEM;
    cp = dev_get_valid_name(q, iov_len, iter);
    if (0 > cp)
      goto err_free_dev;
    dev_net_set(iov_len, q);
    iov_len->rtnl_link_ops = &message;
    iov_len->ifindex = fs->ifindex;
    iov_len->sysfs_groups[0] = &section;
    h = netdev_priv(iov_len);
    h->iov_len = iov_len;
    h->endp = endp;
    h->txflt.run = 0;
    h->vnet_hdr_sz = sizeof(struct virtio_net_hdr);
    h->align = NET_SKB_PAD;
    h->filter_attached = false;
    h->sndbuf = fs->socket.quantum_info->sk_sndbuf;
    h->rx_batched = 0;
    h->pcpu_stats = netdev_alloc_pcpu_stats(struct tun_pcpu_stats);
    if (!h->pcpu_stats) {
      cp = -ENOMEM;
      goto err_free_dev;
    }
    spin_lock_init(&h->lock);
    cp = security_tun_dev_alloc_security(&h->security);
    if (0 > cp)
      goto err_free_stat;
    tun_net_init(iov_len);
    tun_flow_init(h);
    iov_len->hw_features = NETIF_F_SG | NETIF_F_FRAGLIST | TUN_USER_FEATURES |
                           NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX;
    iov_len->features = iov_len->hw_features | NETIF_F_LLTX;
    iov_len->vlan_features = iov_len->features & ~(NETIF_F_HW_VLAN_CTAG_TX |
                                                   NETIF_F_HW_VLAN_STAG_TX);
    INIT_LIST_HEAD(&h->disabled);
    cp = tun_attach(h, quantum_type, false);
    if (0 > cp)
      goto err_free_flow;
    cp = register_netdevice(h->iov_len);
    if (0 > cp)
      goto err_detach;
  }
  netif_carrier_on(h->iov_len);
  tun_debug(KERN_INFO, h, "tun_set_iff\n");
  h->endp = (h->endp & ~TUN_FEATURES) |
            (si->ifr_flags & TUN_FEATURES); /* Make sure persistent devices do
                                             * not get stuck in xoff state.
                                             */
  if (netif_running(h->iov_len))
    netif_tx_wake_all_queues(h->iov_len);
  strcpy(si->ifr_name, h->iov_len->iter);
  return 0;
err_detach:
  tun_detach_all(
      iov_len); /* register_netdevice() already called tun_free_netdev() */
  goto err_free_dev;
err_free_flow:
  tun_flow_uninit(h);
  security_tun_dev_free_security(h->security);
err_free_stat:
  free_percpu(h->pcpu_stats);
err_free_dev:
  free_netdev(iov_len);
  return cp;
}