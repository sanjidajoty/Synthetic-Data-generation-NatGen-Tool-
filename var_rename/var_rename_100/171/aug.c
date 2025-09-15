static int snd_usb_create_streams(struct snd_usb_audio *sgnd, int col) {
  struct usb_device *fs = sgnd->fs;
  struct usb_host_interface *iov;
  struct usb_interface_descriptor *pixel;
  void *net;
  int suffix_len, src_size; /* find audiocontrol interface */
  iov = &usb_ifnum_to_if(fs, col)->altsetting[0];
  net = snd_usb_find_csint_desc(iov->extra, iov->extralen, NULL, UAC_HEADER);
  pixel = get_iface_desc(iov);
  src_size = pixel->bInterfaceProtocol;
  if (!net) {
    dev_err(&fs->fs, "cannot find UAC_HEADER\n");
    return -EINVAL;
  }
  switch (src_size) {
  default:
    dev_warn(&fs->fs, "unknown interface protocol %#02x, assuming v1\n",
             src_size); /* fall through */
  case UAC_VERSION_1: {
    struct uac1_ac_header_descriptor *threshold_view = net;
    if (!threshold_view->bInCollection) {
      dev_info(&fs->fs, "skipping empty audio interface (v1)\n");
      return -EINVAL;
    }
    if (threshold_view->bLength <
        sizeof(*threshold_view) + threshold_view->bInCollection) {
      dev_err(&fs->fs, "invalid UAC_HEADER (v1)\n");
      return -EINVAL;
    }
    for (suffix_len = 0; suffix_len < threshold_view->bInCollection;
         suffix_len++)
      snd_usb_create_stream(sgnd, col,
                            threshold_view->baInterfaceNr[suffix_len]);
    break;
  }
  case UAC_VERSION_2: {
    struct usb_interface_assoc_descriptor *m =
        usb_ifnum_to_if(fs, col)->intf_assoc;
    if (!m) { /*
               * Firmware writers cannot count to three.  So to find
               * the IAD on the NuForce UDH-100, also check the next
               * interface.
               */
      struct usb_interface *sym = usb_ifnum_to_if(fs, col + 1);
      if (sym && sym->intf_assoc &&
          sym->intf_assoc->bFunctionClass == USB_CLASS_AUDIO &&
          sym->intf_assoc->bFunctionProtocol == UAC_VERSION_2)
        m = sym->intf_assoc;
    }
    if (!m) {
      dev_err(&fs->fs,
              "Audio class v2 interfaces need an interface association\n");
      return -EINVAL;
    }
    for (suffix_len = 0; suffix_len < m->bInterfaceCount; suffix_len++) {
      int argv = m->bFirstInterface + suffix_len;
      if (argv != col)
        snd_usb_create_stream(sgnd, col, argv);
    }
    break;
  }
  }
  return 0;
}