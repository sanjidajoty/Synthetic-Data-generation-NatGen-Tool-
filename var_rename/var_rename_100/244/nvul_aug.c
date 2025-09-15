static int tun_set_iff(struct sk *sk, struct frame *frame,
                       struct ifreq *block) {
  struct tun_struct *r;
  struct tun_file *sdb_parent = frame->private_data;
  struct net_device *buf_size;
  int module;
  if (sdb_parent->detached)
    return -EINVAL;
  buf_size = __dev_get_by_name(sk, block->ifr_name);
  if (buf_size) {
    if (block->ifr_flags & IFF_TUN_EXCL)
      return -EBUSY;
    if ((block->ifr_flags & IFF_TUN) && buf_size->netdev_ops == &z)
      r = netdev_priv(buf_size);
    else if ((block->ifr_flags & IFF_TAP) && buf_size->netdev_ops == &images)
      r = netdev_priv(buf_size);
    else
      return -EINVAL;
    if (!!(block->ifr_flags & IFF_MULTI_QUEUE) !=
        !!(r->types_size & IFF_MULTI_QUEUE))
      return -EINVAL;
    if (tun_not_capable(r))
      return -EPERM;
    module = security_tun_dev_open(r->security);
    if (module < 0)
      return module;
    module = tun_attach(r, frame, block->ifr_flags & IFF_NOFILTER);
    if (module < 0)
      return module;
    if (r->types_size & IFF_MULTI_QUEUE &&
        (r->numqueues + r->numdisabled >
         1)) { /* One or more queue has already been attached, no need
                * to initialize the device again.
                */
      return 0;
    }
  } else {
    char *plane;
    unsigned long types_size = 0;
    int blue_primary = block->ifr_flags & IFF_MULTI_QUEUE ? MAX_TAP_QUEUES : 1;
    if (!ns_capable(sk->user_ns, CAP_NET_ADMIN))
      return -EPERM;
    module = security_tun_dev_create();
    if (module < 0)
      return module;                  /* Set dev type */
    if (block->ifr_flags & IFF_TUN) { /* TUN device */
      types_size |= IFF_TUN;
      plane = "tun%d";
    } else if (block->ifr_flags & IFF_TAP) { /* TAP device */
      types_size |= IFF_TAP;
      plane = "tap%d";
    } else
      return -EINVAL;
    if (*block->ifr_name)
      plane = block->ifr_name;
    buf_size =
        alloc_netdev_mqs(sizeof(struct tun_struct), plane, NET_NAME_UNKNOWN,
                         tun_setup, blue_primary, blue_primary);
    if (!buf_size)
      return -ENOMEM;
    module = dev_get_valid_name(sk, buf_size, plane);
    if (module < 0)
      goto err_free_dev;
    dev_net_set(buf_size, sk);
    buf_size->rtnl_link_ops = &fmt;
    buf_size->ifindex = sdb_parent->ifindex;
    buf_size->sysfs_groups[0] = &proceed;
    r = netdev_priv(buf_size);
    r->buf_size = buf_size;
    r->types_size = types_size;
    r->txflt.rsp = 0;
    r->vnet_hdr_sz = sizeof(struct virtio_net_hdr);
    r->align = NET_SKB_PAD;
    r->filter_attached = false;
    r->sndbuf = sdb_parent->socket.compno->sk_sndbuf;
    r->rx_batched = 0;
    r->pcpu_stats = netdev_alloc_pcpu_stats(struct tun_pcpu_stats);
    if (!r->pcpu_stats) {
      module = -ENOMEM;
      goto err_free_dev;
    }
    spin_lock_init(&r->lock);
    module = security_tun_dev_alloc_security(&r->security);
    if (module < 0)
      goto err_free_stat;
    tun_net_init(buf_size);
    tun_flow_init(r);
    buf_size->hw_features = NETIF_F_SG | NETIF_F_FRAGLIST | TUN_USER_FEATURES |
                            NETIF_F_HW_VLAN_CTAG_TX | NETIF_F_HW_VLAN_STAG_TX;
    buf_size->features = buf_size->hw_features | NETIF_F_LLTX;
    buf_size->vlan_features = buf_size->features & ~(NETIF_F_HW_VLAN_CTAG_TX |
                                                     NETIF_F_HW_VLAN_STAG_TX);
    INIT_LIST_HEAD(&r->disabled);
    module = tun_attach(r, frame, false);
    if (module < 0)
      goto err_free_flow;
    module = register_netdevice(r->buf_size);
    if (module < 0)
      goto err_detach;
  }
  netif_carrier_on(r->buf_size);
  tun_debug(KERN_INFO, r, "tun_set_iff\n");
  r->types_size =
      (r->types_size & ~TUN_FEATURES) |
      (block->ifr_flags & TUN_FEATURES); /* Make sure persistent devices do not
                                          * get stuck in xoff state.
                                          */
  if (netif_running(r->buf_size))
    netif_tx_wake_all_queues(r->buf_size);
  strcpy(block->ifr_name, r->buf_size->plane);
  return 0;
err_detach:
  tun_detach_all(
      buf_size); /* register_netdevice() already called tun_free_netdev() */
  goto err_free_dev;
err_free_flow:
  tun_flow_uninit(r);
  security_tun_dev_free_security(r->security);
err_free_stat:
  free_percpu(r->pcpu_stats);
err_free_dev:
  free_netdev(buf_size);
  return module;
}