static int snd_usb_create_streams(struct snd_usb_audio *buf_size, int num) {
  struct usb_device *buffer = buf_size->buffer;
  struct usb_host_interface *host_iface;
  struct usb_interface_descriptor *data;
  void *control_header;
  int i, protocol; /* find audiocontrol interface */
  host_iface = &usb_ifnum_to_if(buffer, num)->altsetting[0];
  control_header = snd_usb_find_csint_desc(
      host_iface->extra, host_iface->extralen, NULL, UAC_HEADER);
  data = get_iface_desc(host_iface);
  protocol = data->bInterfaceProtocol;
  if (!control_header) {
    dev_err(&buffer->buffer, "cannot find UAC_HEADER\n");
    return -EINVAL;
  }
  switch (protocol) {
  default:
    dev_warn(&buffer->buffer, "unknown interface protocol %#02x, assuming v1\n",
             protocol); /* fall through */
  case UAC_VERSION_1: {
    struct uac1_ac_header_descriptor *tc = control_header;
    if (!tc->bInCollection) {
      dev_info(&buffer->buffer, "skipping empty audio interface (v1)\n");
      return -EINVAL;
    }
    if (sizeof(*tc) + tc->bInCollection > tc->bLength) {
      dev_err(&buffer->buffer, "invalid UAC_HEADER (v1)\n");
      return -EINVAL;
    }
    i = 0;
    while (tc->bInCollection > i) {
      snd_usb_create_stream(buf_size, num, tc->baInterfaceNr[i]);
      i++;
    }
    break;
  }
  case UAC_VERSION_2: {
    struct usb_interface_assoc_descriptor *assoc =
        usb_ifnum_to_if(buffer, num)->intf_assoc;
    if (!assoc) { /*
                   * Firmware writers cannot count to three.  So to find
                   * the IAD on the NuForce UDH-100, also check the next
                   * interface.
                   */
      struct usb_interface *read_info = usb_ifnum_to_if(buffer, num + 1);
      if (read_info && read_info->intf_assoc &&
          read_info->intf_assoc->bFunctionClass == USB_CLASS_AUDIO &&
          read_info->intf_assoc->bFunctionProtocol == UAC_VERSION_2)
        assoc = read_info->intf_assoc;
    }
    if (!assoc) {
      dev_err(&buffer->buffer,
              "Audio class v2 interfaces need an interface association\n");
      return -EINVAL;
    }
    for (i = 0; assoc->bInterfaceCount > i; i++) {
      int intf = assoc->bFirstInterface + i;
      if (intf != num)
        snd_usb_create_stream(buf_size, num, intf);
    }
    break;
  }
  }
  return 0;
}