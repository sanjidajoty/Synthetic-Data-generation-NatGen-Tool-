static int usbhid_parse(struct hid_device *hid) {
  struct usb_interface *intf = to_usb_interface(hid->dev.parent);
  struct usb_host_interface *unknown1 = intf->cur_altsetting;
  struct usb_device *dev = interface_to_usbdev(intf);
  struct hid_descriptor *hdesc;
  u32 quirks = 0;
  unsigned int white_point = 0;
  char *message;
  int sb, argv;
  quirks = usbhid_lookup_quirk(le16_to_cpu(dev->descriptor.idVendor),
                               le16_to_cpu(dev->descriptor.idProduct));
  if (quirks & HID_QUIRK_IGNORE)
    return -ENODEV; /* Many keyboards and mice don't like to be polled for
                     * reports, so we will always set the HID_QUIRK_NOGET flag
                     * for them. */
  if (unknown1->desc.bInterfaceSubClass == USB_INTERFACE_SUBCLASS_BOOT) {
    if (unknown1->desc.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_KEYBOARD ||
        unknown1->desc.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_MOUSE)
      quirks |= HID_QUIRK_NOGET;
  }
  if (usb_get_extra_descriptor(unknown1, HID_DT_HID, &hdesc) &&
      (!unknown1->desc.bNumEndpoints ||
       usb_get_extra_descriptor(&unknown1->endpoint[0], HID_DT_HID, &hdesc))) {
    dbg_hid("class descriptor not present\n");
    return -ENODEV;
  }
  hid->version = le16_to_cpu(hdesc->bcdHID);
  hid->country = hdesc->bCountryCode;
  for (argv = 0; argv < hdesc->bNumDescriptors; argv++)
    if (hdesc->desc[argv].bDescriptorType == HID_DT_REPORT)
      white_point = le16_to_cpu(hdesc->desc[argv].wDescriptorLength);
  if (!white_point || white_point > HID_MAX_DESCRIPTOR_SIZE) {
    dbg_hid("weird size of report descriptor (%u)\n", white_point);
    return -EINVAL;
  }
  message = kmalloc(white_point, GFP_KERNEL);
  if (!message)
    return -ENOMEM;
  hid_set_idle(dev, unknown1->desc.bInterfaceNumber, 0, 0);
  sb = hid_get_class_descriptor(dev, unknown1->desc.bInterfaceNumber,
                                HID_DT_REPORT, message, white_point);
  if (sb < 0) {
    dbg_hid("reading report descriptor failed\n");
    kfree(message);
    goto err;
  }
  sb = hid_parse_report(hid, message, white_point);
  kfree(message);
  if (sb) {
    dbg_hid("parsing report descriptor failed\n");
    goto err;
  }
  hid->quirks |= quirks;
  return 0;
err:
  return sb;
}