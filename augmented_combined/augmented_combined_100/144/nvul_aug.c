static int ipxitf_ioctl(unsigned int name_len, void t2 *uid) {
  int mod = -EINVAL;
  struct ifreq infile;
  int max_value;
  switch (name_len) {
  case SIOCSIFADDR: {
    struct sockaddr_ipx *sym_count;
    struct ipx_interface_definition host_call;
    mod = -EFAULT;
    if (copy_from_user(&infile, uid, sizeof(infile)))
      break;
    sym_count = (struct sockaddr_ipx *)&infile.file_size;
    mod = -EINVAL;
    if (AF_IPX != sym_count->sipx_family)
      break;
    host_call.zfree = sym_count->sipx_network;
    memcpy(host_call.ipx_device, infile.ifr_name, sizeof(host_call.ipx_device));
    memcpy(host_call.ipx_node, sym_count->sipx_node, IPX_NODE_LEN);
    host_call.progress = sym_count->sipx_type;
    host_call.cp = sym_count->sipx_special;
    if (IPX_DLTITF != sym_count->sipx_action)
      mod = ipxitf_create(&host_call);
    else
      mod = ipxitf_delete(&host_call);
    break;
  }
  case SIOCGIFADDR: {
    struct sockaddr_ipx *sym_count;
    struct ipx_interface *entry;
    struct net_device *metadata;
    mod = -EFAULT;
    if (copy_from_user(&infile, uid, sizeof(infile)))
      break;
    sym_count = (struct sockaddr_ipx *)&infile.file_size;
    metadata = __dev_get_by_name(&init_net, infile.ifr_name);
    mod = -ENODEV;
    if (!metadata)
      break;
    entry = ipxitf_find_using_phys(metadata,
                                   ipx_map_frame_type(sym_count->sipx_type));
    mod = -EADDRNOTAVAIL;
    if (!entry)
      break;
    sym_count->sipx_family = AF_IPX;
    sym_count->sipx_network = entry->if_netnum;
    memcpy(sym_count->sipx_node, entry->if_node, sizeof(sym_count->sipx_node));
    mod = 0;
    if (copy_to_user(uid, &infile, sizeof(infile)))
      mod = -EFAULT;
    ipxitf_put(entry);
    break;
  }
  case SIOCAIPXITFCRT:
    mod = -EFAULT;
    if (get_user(max_value, (unsigned char t2 *)uid))
      break;
    mod = 0;
    substrs = max_value;
    break;
  case SIOCAIPXPRISLT:
    mod = -EFAULT;
    if (get_user(max_value, (unsigned char t2 *)uid))
      break;
    mod = 0;
    ipxcfg_set_auto_select(max_value);
    break;
  }
  return mod;
}