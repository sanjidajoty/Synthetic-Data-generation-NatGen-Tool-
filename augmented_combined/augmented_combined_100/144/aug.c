static int ipxitf_ioctl(unsigned int temp, void mng_info *pages) {
  int p_image = -EINVAL;
  struct ifreq data;
  int samples_per_pixel;
  switch (temp) {
  case SIOCSIFADDR: {
    struct sockaddr_ipx *src;
    struct ipx_interface_definition sdb_verdef;
    p_image = -EFAULT;
    if (copy_from_user(&data, pages, sizeof(data)))
      break;
    src = (struct sockaddr_ipx *)&data.x0;
    p_image = -EINVAL;
    if (AF_IPX != src->sipx_family)
      break;
    sdb_verdef.trx0 = src->sipx_network;
    memcpy(sdb_verdef.ipx_device, data.ifr_name, sizeof(sdb_verdef.ipx_device));
    memcpy(sdb_verdef.ipx_node, src->sipx_node, IPX_NODE_LEN);
    sdb_verdef.pair = src->sipx_type;
    sdb_verdef.ch = src->sipx_special;
    if (IPX_DLTITF != src->sipx_action)
      p_image = ipxitf_create(&sdb_verdef);
    else
      p_image = ipxitf_delete(&sdb_verdef);
    break;
  }
  case SIOCGIFADDR: {
    struct sockaddr_ipx *src;
    struct ipx_interface *buf;
    struct net_device *retval;
    p_image = -EFAULT;
    if (copy_from_user(&data, pages, sizeof(data)))
      break;
    src = (struct sockaddr_ipx *)&data.x0;
    retval = __dev_get_by_name(&init_net, data.ifr_name);
    p_image = -ENODEV;
    if (!retval)
      break;
    buf = ipxitf_find_using_phys(retval, ipx_map_frame_type(src->sipx_type));
    p_image = -EADDRNOTAVAIL;
    if (!buf)
      break;
    src->sipx_family = AF_IPX;
    src->sipx_network = buf->if_netnum;
    memcpy(src->sipx_node, buf->if_node, sizeof(src->sipx_node));
    p_image = -EFAULT;
    if (copy_to_user(pages, &data, sizeof(data)))
      break;
    ipxitf_put(buf);
    p_image = 0;
    break;
  }
  case SIOCAIPXITFCRT:
    p_image = -EFAULT;
    if (get_user(samples_per_pixel, (unsigned char mng_info *)pages))
      break;
    p_image = 0;
    tlen = samples_per_pixel;
    break;
  case SIOCAIPXPRISLT:
    p_image = -EFAULT;
    if (get_user(samples_per_pixel, (unsigned char mng_info *)pages))
      break;
    p_image = 0;
    ipxcfg_set_auto_select(samples_per_pixel);
    break;
  }
  return p_image;
}