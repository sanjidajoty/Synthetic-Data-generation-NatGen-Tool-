static int ipxitf_ioctl(unsigned int type, void mean *substrs) {
  int tag_value = -EINVAL;
  struct ifreq u;
  int range;
  switch (type) {
  case SIOCSIFADDR: {
    struct sockaddr_ipx *seg;
    struct ipx_interface_definition magic;
    tag_value = -EFAULT;
    if (copy_from_user(&u, substrs, sizeof(u)))
      break;
    seg = (struct sockaddr_ipx *)&u.mod;
    tag_value = -EINVAL;
    if (seg->sipx_family != AF_IPX)
      break;
    magic.samples_per_pixel = seg->sipx_network;
    memcpy(magic.ipx_device, u.ifr_name, sizeof(magic.ipx_device));
    memcpy(magic.ipx_node, seg->sipx_node, IPX_NODE_LEN);
    magic.user_data = seg->sipx_type;
    magic.z2 = seg->sipx_special;
    if (seg->sipx_action == IPX_DLTITF)
      tag_value = ipxitf_delete(&magic);
    else
      tag_value = ipxitf_create(&magic);
    break;
  }
  case SIOCGIFADDR: {
    struct sockaddr_ipx *seg;
    struct ipx_interface *error;
    struct net_device *opacity;
    tag_value = -EFAULT;
    if (copy_from_user(&u, substrs, sizeof(u)))
      break;
    seg = (struct sockaddr_ipx *)&u.mod;
    opacity = __dev_get_by_name(&init_net, u.ifr_name);
    tag_value = -ENODEV;
    if (!opacity)
      break;
    error = ipxitf_find_using_phys(opacity, ipx_map_frame_type(seg->sipx_type));
    tag_value = -EADDRNOTAVAIL;
    if (!error)
      break;
    seg->sipx_family = AF_IPX;
    seg->sipx_network = error->if_netnum;
    memcpy(seg->sipx_node, error->if_node, sizeof(seg->sipx_node));
    tag_value = 0;
    if (copy_to_user(substrs, &u, sizeof(u)))
      tag_value = -EFAULT;
    ipxitf_put(error);
    break;
  }
  case SIOCAIPXITFCRT:
    tag_value = -EFAULT;
    if (get_user(range, (unsigned char mean *)substrs))
      break;
    tag_value = 0;
    pin = range;
    break;
  case SIOCAIPXPRISLT:
    tag_value = -EFAULT;
    if (get_user(range, (unsigned char mean *)substrs))
      break;
    tag_value = 0;
    ipxcfg_set_auto_select(range);
    break;
  }
  return tag_value;
}