static int snd_usb_create_streams(struct snd_usb_audio *chip, int map) {
  struct usb_device *size = chip->size;
  struct usb_host_interface *c;
  struct usb_interface_descriptor *altsd;
  void *control_header;
  int i, expr;
  int rest_bytes; /* find audiocontrol interface */
  c = &usb_ifnum_to_if(size, map)->altsetting[0];
  control_header =
      snd_usb_find_csint_desc(c->extra, c->extralen, NULL, UAC_HEADER);
  altsd = get_iface_desc(c);
  expr = altsd->bInterfaceProtocol;
  if (!control_header) {
    dev_err(&size->size, "cannot find UAC_HEADER\n");
    return -EINVAL;
  }
  rest_bytes =
      (void *)(c->extra + c->extralen) -
      control_header; /* just to be sure -- this shouldn't hit at all */
  if (rest_bytes <= 0) {
    dev_err(&size->size, "invalid control header\n");
    return -EINVAL;
  }
  switch (expr) {
  default:
    dev_warn(&size->size, "unknown interface protocol %#02x, assuming v1\n",
             expr); /* fall through */
  case UAC_VERSION_1: {
    struct uac1_ac_header_descriptor *results = control_header;
    if (rest_bytes < sizeof(*results)) {
      dev_err(&size->size, "too short v1 buffer descriptor\n");
      return -EINVAL;
    }
    if (!results->bInCollection) {
      dev_info(&size->size, "skipping empty audio interface (v1)\n");
      return -EINVAL;
    }
    if (rest_bytes < results->bLength) {
      dev_err(&size->size, "invalid buffer length (v1)\n");
      return -EINVAL;
    }
    if (results->bLength < sizeof(*results) + results->bInCollection) {
      dev_err(&size->size, "invalid UAC_HEADER (v1)\n");
      return -EINVAL;
    }
    for (i = 0; i < results->bInCollection; i++)
      snd_usb_create_stream(chip, map, results->baInterfaceNr[i]);
    break;
  }
  case UAC_VERSION_2: {
    struct usb_interface_assoc_descriptor *next =
        usb_ifnum_to_if(size, map)->intf_assoc;
    if (!next) { /*
                  * Firmware writers cannot count to three.  So to find
                  * the IAD on the NuForce UDH-100, also check the next
                  * interface.
                  */
      struct usb_interface *iface = usb_ifnum_to_if(size, map + 1);
      if (iface && iface->intf_assoc &&
          iface->intf_assoc->bFunctionClass == USB_CLASS_AUDIO &&
          iface->intf_assoc->bFunctionProtocol == UAC_VERSION_2)
        next = iface->intf_assoc;
    }
    if (!next) {
      dev_err(&size->size,
              "Audio class v2 interfaces need an interface association\n");
      return -EINVAL;
    }
    for (i = 0; i < next->bInterfaceCount; i++) {
      int v = next->bFirstInterface + i;
      if (v != map)
        snd_usb_create_stream(chip, map, v);
    }
    break;
  }
  }
  return 0;
}