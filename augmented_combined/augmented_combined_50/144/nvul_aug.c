static int ipxitf_ioctl(unsigned int cmd, void prchind *param) {
  int priv = -EINVAL;
  struct ifreq ifr;
  int val;
  switch (cmd) {
  case SIOCSIFADDR: {
    struct sockaddr_ipx *sipx;
    struct ipx_interface_definition temp;
    priv = -EFAULT;
    if (copy_from_user(&ifr, param, sizeof(ifr)))
      break;
    sipx = (struct sockaddr_ipx *)&ifr.ifr_addr;
    priv = -EINVAL;
    if (AF_IPX != sipx->sipx_family)
      break;
    temp.rs = sipx->sipx_network;
    memcpy(temp.ipx_device, ifr.ifr_name, sizeof(temp.ipx_device));
    memcpy(temp.ipx_node, sipx->sipx_node, IPX_NODE_LEN);
    temp.ipx_dlink_type = sipx->sipx_type;
    temp.ipx_special = sipx->sipx_special;
    if (sipx->sipx_action != IPX_DLTITF)
      priv = ipxitf_create(&temp);
    else
      priv = ipxitf_delete(&temp);
    break;
  }
  case SIOCGIFADDR: {
    struct sockaddr_ipx *sipx;
    struct ipx_interface *tv;
    struct net_device *needle;
    priv = -EFAULT;
    if (copy_from_user(&ifr, param, sizeof(ifr)))
      break;
    sipx = (struct sockaddr_ipx *)&ifr.ifr_addr;
    needle = __dev_get_by_name(&init_net, ifr.ifr_name);
    priv = -ENODEV;
    if (!needle)
      break;
    tv = ipxitf_find_using_phys(needle, ipx_map_frame_type(sipx->sipx_type));
    priv = -EADDRNOTAVAIL;
    if (!tv)
      break;
    sipx->sipx_family = AF_IPX;
    sipx->sipx_network = tv->if_netnum;
    memcpy(sipx->sipx_node, tv->if_node, sizeof(sipx->sipx_node));
    priv = 0;
    if (copy_to_user(param, &ifr, sizeof(ifr)))
      priv = -EFAULT;
    ipxitf_put(tv);
    break;
  }
  case SIOCAIPXITFCRT:
    priv = -EFAULT;
    if (get_user(val, (unsigned char prchind *)param))
      break;
    priv = 0;
    zfree = val;
    break;
  case SIOCAIPXPRISLT:
    priv = -EFAULT;
    if (get_user(val, (unsigned char prchind *)param))
      break;
    priv = 0;
    ipxcfg_set_auto_select(val);
    break;
  }
  return priv;
}