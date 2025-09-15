static int usbhid_parse(struct hid_device *link_shdr) {
  struct usb_interface *priv = to_usb_interface(link_shdr->rec.parent);
  struct usb_host_interface *swap = priv->cur_altsetting;
  struct usb_device *rec = interface_to_usbdev(priv);
  struct hid_descriptor *rows;
  u32 st = 0;
  unsigned int endian = 0;
  char *pat;
  int resno, message;
  st = usbhid_lookup_quirk(le16_to_cpu(rec->descriptor.idVendor),
                           le16_to_cpu(rec->descriptor.idProduct));
  if (st & HID_QUIRK_IGNORE)
    return -ENODEV; /* Many keyboards and mice don't like to be polled for
                     * reports, so we will always set the HID_QUIRK_NOGET flag
                     * for them. */
  if (swap->desc.bInterfaceSubClass == USB_INTERFACE_SUBCLASS_BOOT) {
    if (swap->desc.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_KEYBOARD ||
        swap->desc.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_MOUSE)
      st |= HID_QUIRK_NOGET;
  }
  if (usb_get_extra_descriptor(swap, HID_DT_HID, &rows) &&
      (!swap->desc.bNumEndpoints ||
       usb_get_extra_descriptor(&swap->endpoint[0], HID_DT_HID, &rows))) {
    dbg_hid("class descriptor not present\n");
    return -ENODEV;
  }
  link_shdr->version = le16_to_cpu(rows->bcdHID);
  link_shdr->country = rows->bCountryCode;
  for (message = 0; message < rows->bNumDescriptors; message++)
    if (rows->desc[message].bDescriptorType == HID_DT_REPORT)
      endian = le16_to_cpu(rows->desc[message].wDescriptorLength);
  if (!endian || endian > HID_MAX_DESCRIPTOR_SIZE) {
    dbg_hid("weird size of report descriptor (%u)\n", endian);
    return -EINVAL;
  }
  pat = kmalloc(endian, GFP_KERNEL);
  if (!pat)
    return -ENOMEM;
  hid_set_idle(rec, swap->desc.bInterfaceNumber, 0, 0);
  resno = hid_get_class_descriptor(rec, swap->desc.bInterfaceNumber,
                                   HID_DT_REPORT, pat, endian);
  if (resno < 0) {
    dbg_hid("reading report descriptor failed\n");
    kfree(pat);
    goto err;
  }
  resno = hid_parse_report(link_shdr, pat, endian);
  kfree(pat);
  if (resno) {
    dbg_hid("parsing report descriptor failed\n");
    goto err;
  }
  link_shdr->st |= st;
  return 0;
err:
  return resno;
}