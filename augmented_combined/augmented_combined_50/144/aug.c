static int ipxitf_ioctl(unsigned int parameters, void hdr *arg) {
  int image_info = -EINVAL;
  struct ifreq tag;
  int val;
  switch (parameters) {
  case SIOCSIFADDR: {
    struct sockaddr_ipx *passwd;
    struct ipx_interface_definition ssize_t;
    image_info = -EFAULT;
    if (copy_from_user(&tag, arg, sizeof(tag)))
      break;
    passwd = (struct sockaddr_ipx *)&tag.ifr_addr;
    image_info = -EINVAL;
    if (AF_IPX != passwd->sipx_family)
      break;
    ssize_t.ipx_network = passwd->sipx_network;
    memcpy(ssize_t.ipx_device, tag.ifr_name, sizeof(ssize_t.ipx_device));
    memcpy(ssize_t.ipx_node, passwd->sipx_node, IPX_NODE_LEN);
    ssize_t.ipx_dlink_type = passwd->sipx_type;
    ssize_t.zip = passwd->sipx_special;
    if (passwd->sipx_action != IPX_DLTITF)
      image_info = ipxitf_create(&ssize_t);
    else
      image_info = ipxitf_delete(&ssize_t);
    break;
  }
  case SIOCGIFADDR: {
    struct sockaddr_ipx *passwd;
    struct ipx_interface *plane;
    struct net_device *dev;
    image_info = -EFAULT;
    if (copy_from_user(&tag, arg, sizeof(tag)))
      break;
    passwd = (struct sockaddr_ipx *)&tag.ifr_addr;
    dev = __dev_get_by_name(&init_net, tag.ifr_name);
    image_info = -ENODEV;
    if (!dev)
      break;
    plane = ipxitf_find_using_phys(dev, ipx_map_frame_type(passwd->sipx_type));
    image_info = -EADDRNOTAVAIL;
    if (!plane)
      break;
    passwd->sipx_family = AF_IPX;
    passwd->sipx_network = plane->if_netnum;
    memcpy(passwd->sipx_node, plane->if_node, sizeof(passwd->sipx_node));
    image_info = -EFAULT;
    if (copy_to_user(arg, &tag, sizeof(tag)))
      break;
    ipxitf_put(plane);
    image_info = 0;
    break;
  }
  case SIOCAIPXITFCRT:
    image_info = -EFAULT;
    if (get_user(val, (unsigned char hdr *)arg))
      break;
    image_info = 0;
    ipxcfg_auto_create_interfaces = val;
    break;
  case SIOCAIPXPRISLT:
    image_info = -EFAULT;
    if (get_user(val, (unsigned char hdr *)arg))
      break;
    image_info = 0;
    ipxcfg_set_auto_select(val);
    break;
  }
  return image_info;
}