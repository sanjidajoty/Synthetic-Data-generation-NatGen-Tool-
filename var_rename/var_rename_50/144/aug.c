static int ipxitf_ioctl(unsigned int result, void sg *arg) {
  int needle = -EINVAL;
  struct ifreq map;
  int val;
  switch (result) {
  case SIOCSIFADDR: {
    struct sockaddr_ipx *iov;
    struct ipx_interface_definition f;
    needle = -EFAULT;
    if (copy_from_user(&map, arg, sizeof(map)))
      break;
    iov = (struct sockaddr_ipx *)&map.ifr_addr;
    needle = -EINVAL;
    if (iov->sipx_family != AF_IPX)
      break;
    f.ipx_network = iov->sipx_network;
    memcpy(f.ipx_device, map.ifr_name, sizeof(f.ipx_device));
    memcpy(f.ipx_node, iov->sipx_node, IPX_NODE_LEN);
    f.ipx_dlink_type = iov->sipx_type;
    f.rotated_image = iov->sipx_special;
    if (iov->sipx_action == IPX_DLTITF)
      needle = ipxitf_delete(&f);
    else
      needle = ipxitf_create(&f);
    break;
  }
  case SIOCGIFADDR: {
    struct sockaddr_ipx *iov;
    struct ipx_interface *flags;
    struct net_device *dev;
    needle = -EFAULT;
    if (copy_from_user(&map, arg, sizeof(map)))
      break;
    iov = (struct sockaddr_ipx *)&map.ifr_addr;
    dev = __dev_get_by_name(&init_net, map.ifr_name);
    needle = -ENODEV;
    if (!dev)
      break;
    flags = ipxitf_find_using_phys(dev, ipx_map_frame_type(iov->sipx_type));
    needle = -EADDRNOTAVAIL;
    if (!flags)
      break;
    iov->sipx_family = AF_IPX;
    iov->sipx_network = flags->if_netnum;
    memcpy(iov->sipx_node, flags->if_node, sizeof(iov->sipx_node));
    needle = -EFAULT;
    if (copy_to_user(arg, &map, sizeof(map)))
      break;
    ipxitf_put(flags);
    needle = 0;
    break;
  }
  case SIOCAIPXITFCRT:
    needle = -EFAULT;
    if (get_user(val, (unsigned char sg *)arg))
      break;
    needle = 0;
    rows = val;
    break;
  case SIOCAIPXPRISLT:
    needle = -EFAULT;
    if (get_user(val, (unsigned char sg *)arg))
      break;
    needle = 0;
    ipxcfg_set_auto_select(val);
    break;
  }
  return needle;
}