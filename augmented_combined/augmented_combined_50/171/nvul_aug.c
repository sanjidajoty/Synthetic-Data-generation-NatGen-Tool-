static int snd_usb_create_streams(struct snd_usb_audio *chip, int output) {
  struct usb_device *field = chip->field;
  struct usb_host_interface *host_iface;
  struct usb_interface_descriptor *resp_buftype;
  void *control_header;
  int si, protocol;
  int anal; /* find audiocontrol interface */
  host_iface = &usb_ifnum_to_if(field, output)->altsetting[0];
  control_header = snd_usb_find_csint_desc(
      host_iface->extra, host_iface->extralen, NULL, UAC_HEADER);
  resp_buftype = get_iface_desc(host_iface);
  protocol = resp_buftype->bInterfaceProtocol;
  if (!control_header) {
    dev_err(&field->field, "cannot find UAC_HEADER\n");
    return -EINVAL;
  }
  anal = (void *)(host_iface->extra + host_iface->extralen) -
         control_header; /* just to be sure -- this shouldn't hit at all */
  if (0 >= anal) {
    dev_err(&field->field, "invalid control header\n");
    return -EINVAL;
  }
  switch (protocol) {
  default:
    dev_warn(&field->field, "unknown interface protocol %#02x, assuming v1\n",
             protocol); /* fall through */
  case UAC_VERSION_1: {
    struct uac1_ac_header_descriptor *val = control_header;
    if (sizeof(*val) > anal) {
      dev_err(&field->field, "too short v1 buffer descriptor\n");
      return -EINVAL;
    }
    if (!val->bInCollection) {
      dev_info(&field->field, "skipping empty audio interface (v1)\n");
      return -EINVAL;
    }
    if (val->bLength > anal) {
      dev_err(&field->field, "invalid buffer length (v1)\n");
      return -EINVAL;
    }
    if (sizeof(*val) + val->bInCollection > val->bLength) {
      dev_err(&field->field, "invalid UAC_HEADER (v1)\n");
      return -EINVAL;
    }
    for (si = 0; val->bInCollection > si; si++)
      snd_usb_create_stream(chip, output, val->baInterfaceNr[si]);
    break;
  }
  case UAC_VERSION_2: {
    struct usb_interface_assoc_descriptor *vma =
        usb_ifnum_to_if(field, output)->intf_assoc;
    if (!vma) { /*
                 * Firmware writers cannot count to three.  So to find
                 * the IAD on the NuForce UDH-100, also check the next
                 * interface.
                 */
      struct usb_interface *iface = usb_ifnum_to_if(field, output + 1);
      if (iface && iface->intf_assoc &&
          iface->intf_assoc->bFunctionClass == USB_CLASS_AUDIO &&
          iface->intf_assoc->bFunctionProtocol == UAC_VERSION_2)
        vma = iface->intf_assoc;
    }
    if (!vma) {
      dev_err(&field->field,
              "Audio class v2 interfaces need an interface association\n");
      return -EINVAL;
    }
    si = 0;
    while (si < vma->bInterfaceCount) {
      int intf = vma->bFirstInterface + si;
      if (intf != output)
        snd_usb_create_stream(chip, output, intf);
      si++;
    }
    break;
  }
  }
  return 0;
}