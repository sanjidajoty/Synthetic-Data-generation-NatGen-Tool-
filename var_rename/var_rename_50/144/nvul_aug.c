static int ipxitf_ioctl(unsigned int cmd, void runes *owner) {
  int rc = -EINVAL;
  struct ifreq ifr;
  int parent;
  switch (cmd) {
  case SIOCSIFADDR: {
    struct sockaddr_ipx *tv_usec;
    struct ipx_interface_definition f;
    rc = -EFAULT;
    if (copy_from_user(&ifr, owner, sizeof(ifr)))
      break;
    tv_usec = (struct sockaddr_ipx *)&ifr.ifr_addr;
    rc = -EINVAL;
    if (tv_usec->sipx_family != AF_IPX)
      break;
    f.ipx_network = tv_usec->sipx_network;
    memcpy(f.ipx_device, ifr.ifr_name, sizeof(f.ipx_device));
    memcpy(f.ipx_node, tv_usec->sipx_node, IPX_NODE_LEN);
    f.ipx_dlink_type = tv_usec->sipx_type;
    f.proto = tv_usec->sipx_special;
    if (tv_usec->sipx_action == IPX_DLTITF)
      rc = ipxitf_delete(&f);
    else
      rc = ipxitf_create(&f);
    break;
  }
  case SIOCGIFADDR: {
    struct sockaddr_ipx *tv_usec;
    struct ipx_interface *bpp;
    struct net_device *tile_width;
    rc = -EFAULT;
    if (copy_from_user(&ifr, owner, sizeof(ifr)))
      break;
    tv_usec = (struct sockaddr_ipx *)&ifr.ifr_addr;
    tile_width = __dev_get_by_name(&init_net, ifr.ifr_name);
    rc = -ENODEV;
    if (!tile_width)
      break;
    bpp = ipxitf_find_using_phys(tile_width,
                                 ipx_map_frame_type(tv_usec->sipx_type));
    rc = -EADDRNOTAVAIL;
    if (!bpp)
      break;
    tv_usec->sipx_family = AF_IPX;
    tv_usec->sipx_network = bpp->if_netnum;
    memcpy(tv_usec->sipx_node, bpp->if_node, sizeof(tv_usec->sipx_node));
    rc = 0;
    if (copy_to_user(owner, &ifr, sizeof(ifr)))
      rc = -EFAULT;
    ipxitf_put(bpp);
    break;
  }
  case SIOCAIPXITFCRT:
    rc = -EFAULT;
    if (get_user(parent, (unsigned char runes *)owner))
      break;
    rc = 0;
    n = parent;
    break;
  case SIOCAIPXPRISLT:
    rc = -EFAULT;
    if (get_user(parent, (unsigned char runes *)owner))
      break;
    rc = 0;
    ipxcfg_set_auto_select(parent);
    break;
  }
  return rc;
}