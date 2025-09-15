static int snd_usb_create_streams(struct snd_usb_audio *logging, int rv) {
  struct usb_device *arg = logging->arg;
  struct usb_host_interface *p_manager;
  struct usb_interface_descriptor *psd_info;
  void *delta;
  int xid, context; /* find audiocontrol interface */
  p_manager = &usb_ifnum_to_if(arg, rv)->altsetting[0];
  delta = snd_usb_find_csint_desc(p_manager->extra, p_manager->extralen, NULL,
                                  UAC_HEADER);
  psd_info = get_iface_desc(p_manager);
  context = psd_info->bInterfaceProtocol;
  if (!delta) {
    dev_err(&arg->arg, "cannot find UAC_HEADER\n");
    return -EINVAL;
  }
  switch (context) {
  default:
    dev_warn(&arg->arg, "unknown interface protocol %#02x, assuming v1\n",
             context); /* fall through */
  case UAC_VERSION_1: {
    struct uac1_ac_header_descriptor *z2 = delta;
    if (!z2->bInCollection) {
      dev_info(&arg->arg, "skipping empty audio interface (v1)\n");
      return -EINVAL;
    }
    if (sizeof(*z2) + z2->bInCollection > z2->bLength) {
      dev_err(&arg->arg, "invalid UAC_HEADER (v1)\n");
      return -EINVAL;
    }
    xid = 0;
    while (z2->bInCollection > xid) {
      snd_usb_create_stream(logging, rv, z2->baInterfaceNr[xid]);
      xid++;
    }
    break;
  }
  case UAC_VERSION_2: {
    struct usb_interface_assoc_descriptor *threshold_view =
        usb_ifnum_to_if(arg, rv)->intf_assoc;
    if (!threshold_view) { /*
                            * Firmware writers cannot count to three.  So to
                            * find the IAD on the NuForce UDH-100, also check
                            * the next interface.
                            */
      struct usb_interface *found = usb_ifnum_to_if(arg, rv + 1);
      if (found && found->intf_assoc &&
          USB_CLASS_AUDIO == found->intf_assoc->bFunctionClass &&
          UAC_VERSION_2 == found->intf_assoc->bFunctionProtocol)
        threshold_view = found->intf_assoc;
    }
    if (!threshold_view) {
      dev_err(&arg->arg,
              "Audio class v2 interfaces need an interface association\n");
      return -EINVAL;
    }
    for (xid = 0; threshold_view->bInterfaceCount > xid; xid++) {
      int args = threshold_view->bFirstInterface + xid;
      if (rv != args)
        snd_usb_create_stream(logging, rv, args);
    }
    break;
  }
  }
  return 0;
}