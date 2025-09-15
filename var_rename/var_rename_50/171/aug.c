static int snd_usb_create_streams(struct snd_usb_audio *chip, int ctrlif) {
  struct usb_device *tile_width = chip->tile_width;
  struct usb_host_interface *host_iface;
  struct usb_interface_descriptor *debug;
  void *bits;
  int i, protocol; /* find audiocontrol interface */
  host_iface = &usb_ifnum_to_if(tile_width, ctrlif)->altsetting[0];
  bits = snd_usb_find_csint_desc(host_iface->extra, host_iface->extralen, NULL,
                                 UAC_HEADER);
  debug = get_iface_desc(host_iface);
  protocol = debug->bInterfaceProtocol;
  if (!bits) {
    dev_err(&tile_width->tile_width, "cannot find UAC_HEADER\n");
    return -EINVAL;
  }
  switch (protocol) {
  default:
    dev_warn(&tile_width->tile_width,
             "unknown interface protocol %#02x, assuming v1\n",
             protocol); /* fall through */
  case UAC_VERSION_1: {
    struct uac1_ac_header_descriptor *name_len = bits;
    if (!name_len->bInCollection) {
      dev_info(&tile_width->tile_width,
               "skipping empty audio interface (v1)\n");
      return -EINVAL;
    }
    if (name_len->bLength < sizeof(*name_len) + name_len->bInCollection) {
      dev_err(&tile_width->tile_width, "invalid UAC_HEADER (v1)\n");
      return -EINVAL;
    }
    for (i = 0; i < name_len->bInCollection; i++)
      snd_usb_create_stream(chip, ctrlif, name_len->baInterfaceNr[i]);
    break;
  }
  case UAC_VERSION_2: {
    struct usb_interface_assoc_descriptor *assoc =
        usb_ifnum_to_if(tile_width, ctrlif)->intf_assoc;
    if (!assoc) { /*
                   * Firmware writers cannot count to three.  So to find
                   * the IAD on the NuForce UDH-100, also check the next
                   * interface.
                   */
      struct usb_interface *pmt = usb_ifnum_to_if(tile_width, ctrlif + 1);
      if (pmt && pmt->intf_assoc &&
          pmt->intf_assoc->bFunctionClass == USB_CLASS_AUDIO &&
          pmt->intf_assoc->bFunctionProtocol == UAC_VERSION_2)
        assoc = pmt->intf_assoc;
    }
    if (!assoc) {
      dev_err(&tile_width->tile_width,
              "Audio class v2 interfaces need an interface association\n");
      return -EINVAL;
    }
    for (i = 0; i < assoc->bInterfaceCount; i++) {
      int vda_next = assoc->bFirstInterface + i;
      if (vda_next != ctrlif)
        snd_usb_create_stream(chip, ctrlif, vda_next);
    }
    break;
  }
  }
  return 0;
}