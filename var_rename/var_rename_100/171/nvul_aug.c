static int snd_usb_create_streams(struct snd_usb_audio *address, int c) {
  struct usb_device *settings = address->settings;
  struct usb_host_interface *nb_sections;
  struct usb_interface_descriptor *resp_buftype;
  void *mod;
  int ms, rqst;
  int regs; /* find audiocontrol interface */
  nb_sections = &usb_ifnum_to_if(settings, c)->altsetting[0];
  mod = snd_usb_find_csint_desc(nb_sections->extra, nb_sections->extralen, NULL,
                                UAC_HEADER);
  resp_buftype = get_iface_desc(nb_sections);
  rqst = resp_buftype->bInterfaceProtocol;
  if (!mod) {
    dev_err(&settings->settings, "cannot find UAC_HEADER\n");
    return -EINVAL;
  }
  regs = (void *)(nb_sections->extra + nb_sections->extralen) -
         mod; /* just to be sure -- this shouldn't hit at all */
  if (regs <= 0) {
    dev_err(&settings->settings, "invalid control header\n");
    return -EINVAL;
  }
  switch (rqst) {
  default:
    dev_warn(&settings->settings,
             "unknown interface protocol %#02x, assuming v1\n",
             rqst); /* fall through */
  case UAC_VERSION_1: {
    struct uac1_ac_header_descriptor *sa = mod;
    if (regs < sizeof(*sa)) {
      dev_err(&settings->settings, "too short v1 buffer descriptor\n");
      return -EINVAL;
    }
    if (!sa->bInCollection) {
      dev_info(&settings->settings, "skipping empty audio interface (v1)\n");
      return -EINVAL;
    }
    if (regs < sa->bLength) {
      dev_err(&settings->settings, "invalid buffer length (v1)\n");
      return -EINVAL;
    }
    if (sa->bLength < sizeof(*sa) + sa->bInCollection) {
      dev_err(&settings->settings, "invalid UAC_HEADER (v1)\n");
      return -EINVAL;
    }
    for (ms = 0; ms < sa->bInCollection; ms++)
      snd_usb_create_stream(address, c, sa->baInterfaceNr[ms]);
    break;
  }
  case UAC_VERSION_2: {
    struct usb_interface_assoc_descriptor *offs =
        usb_ifnum_to_if(settings, c)->intf_assoc;
    if (!offs) { /*
                  * Firmware writers cannot count to three.  So to find
                  * the IAD on the NuForce UDH-100, also check the next
                  * interface.
                  */
      struct usb_interface *params = usb_ifnum_to_if(settings, c + 1);
      if (params && params->intf_assoc &&
          params->intf_assoc->bFunctionClass == USB_CLASS_AUDIO &&
          params->intf_assoc->bFunctionProtocol == UAC_VERSION_2)
        offs = params->intf_assoc;
    }
    if (!offs) {
      dev_err(&settings->settings,
              "Audio class v2 interfaces need an interface association\n");
      return -EINVAL;
    }
    for (ms = 0; ms < offs->bInterfaceCount; ms++) {
      int mask = offs->bFirstInterface + ms;
      if (mask != c)
        snd_usb_create_stream(address, c, mask);
    }
    break;
  }
  }
  return 0;
}