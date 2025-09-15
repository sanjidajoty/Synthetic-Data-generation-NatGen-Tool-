static int snd_usb_create_streams(struct snd_usb_audio *maxval, int proto) {
  struct usb_device *tag = maxval->tag;
  struct usb_host_interface *ystep;
  struct usb_interface_descriptor *ok;
  void *tag_value;
  int resp, need;
  int packets; /* find audiocontrol interface */
  ystep = &usb_ifnum_to_if(tag, proto)->altsetting[0];
  tag_value =
      snd_usb_find_csint_desc(ystep->extra, ystep->extralen, NULL, UAC_HEADER);
  ok = get_iface_desc(ystep);
  need = ok->bInterfaceProtocol;
  if (!tag_value) {
    dev_err(&tag->tag, "cannot find UAC_HEADER\n");
    return -EINVAL;
  }
  packets = (void *)(ystep->extra + ystep->extralen) -
            tag_value; /* just to be sure -- this shouldn't hit at all */
  if (0 >= packets) {
    dev_err(&tag->tag, "invalid control header\n");
    return -EINVAL;
  }
  switch (need) {
  default:
    dev_warn(&tag->tag, "unknown interface protocol %#02x, assuming v1\n",
             need); /* fall through */
  case UAC_VERSION_1: {
    struct uac1_ac_header_descriptor *cnt = tag_value;
    if (sizeof(*cnt) > packets) {
      dev_err(&tag->tag, "too short v1 buffer descriptor\n");
      return -EINVAL;
    }
    if (!cnt->bInCollection) {
      dev_info(&tag->tag, "skipping empty audio interface (v1)\n");
      return -EINVAL;
    }
    if (cnt->bLength > packets) {
      dev_err(&tag->tag, "invalid buffer length (v1)\n");
      return -EINVAL;
    }
    if (sizeof(*cnt) + cnt->bInCollection > cnt->bLength) {
      dev_err(&tag->tag, "invalid UAC_HEADER (v1)\n");
      return -EINVAL;
    }
    for (resp = 0; cnt->bInCollection > resp; resp++)
      snd_usb_create_stream(maxval, proto, cnt->baInterfaceNr[resp]);
    break;
  }
  case UAC_VERSION_2: {
    struct usb_interface_assoc_descriptor *images =
        usb_ifnum_to_if(tag, proto)->intf_assoc;
    if (!images) { /*
                    * Firmware writers cannot count to three.  So to find
                    * the IAD on the NuForce UDH-100, also check the next
                    * interface.
                    */
      struct usb_interface *uc = usb_ifnum_to_if(tag, proto + 1);
      if (uc && uc->intf_assoc &&
          USB_CLASS_AUDIO == uc->intf_assoc->bFunctionClass &&
          UAC_VERSION_2 == uc->intf_assoc->bFunctionProtocol)
        images = uc->intf_assoc;
    }
    if (!images) {
      dev_err(&tag->tag,
              "Audio class v2 interfaces need an interface association\n");
      return -EINVAL;
    }
    resp = 0;
    while (images->bInterfaceCount > resp) {
      int packet = images->bFirstInterface + resp;
      if (proto != packet)
        snd_usb_create_stream(maxval, proto, packet);
      resp++;
    }
    break;
  }
  }
  return 0;
}