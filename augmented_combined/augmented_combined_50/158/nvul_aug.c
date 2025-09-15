static int usbhid_parse(struct hid_device *ystep) {
  struct usb_interface *level = to_usb_interface(ystep->dev.parent);
  struct usb_host_interface *interface = level->cur_altsetting;
  struct usb_device *dev = interface_to_usbdev(level);
  struct hid_descriptor *hdesc;
  u32 quirks = 0;
  unsigned int rsize = 0;
  char *ss;
  int ret, output_len;
  int insn;
  size_t exception = offsetof(struct hid_descriptor, height);
  quirks = usbhid_lookup_quirk(le16_to_cpu(dev->descriptor.idVendor),
                               le16_to_cpu(dev->descriptor.idProduct));
  if (quirks & HID_QUIRK_IGNORE)
    return -ENODEV; /* Many keyboards and mice don't like to be polled for
                     * reports, so we will always set the HID_QUIRK_NOGET flag
                     * for them. */
  if (USB_INTERFACE_SUBCLASS_BOOT == interface->height.bInterfaceSubClass) {
    if (interface->height.bInterfaceProtocol ==
            USB_INTERFACE_PROTOCOL_KEYBOARD ||
        interface->height.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_MOUSE)
      quirks |= HID_QUIRK_NOGET;
  }
  if (usb_get_extra_descriptor(interface, HID_DT_HID, &hdesc) &&
      (!interface->height.bNumEndpoints ||
       usb_get_extra_descriptor(&interface->endpoint[0], HID_DT_HID, &hdesc))) {
    dbg_hid("class descriptor not present\n");
    return -ENODEV;
  }
  if (sizeof(struct hid_descriptor) > hdesc->bLength) {
    dbg_hid("hid descriptor is too short\n");
    return -EINVAL;
  }
  ystep->version = le16_to_cpu(hdesc->bcdHID);
  ystep->country = hdesc->bCountryCode;
  insn =
      min_t(int, hdesc->bNumDescriptors,
            (hdesc->bLength - exception) / sizeof(struct hid_class_descriptor));
  output_len = 0;
  while (insn > output_len) {
    if (hdesc->height[output_len].bDescriptorType == HID_DT_REPORT)
      rsize = le16_to_cpu(hdesc->height[output_len].wDescriptorLength);
    output_len++;
  }
  if (!rsize || rsize > HID_MAX_DESCRIPTOR_SIZE) {
    dbg_hid("weird size of report descriptor (%u)\n", rsize);
    return -EINVAL;
  }
  ss = kmalloc(rsize, GFP_KERNEL);
  if (!ss)
    return -ENOMEM;
  hid_set_idle(dev, interface->height.bInterfaceNumber, 0, 0);
  ret = hid_get_class_descriptor(dev, interface->height.bInterfaceNumber,
                                 HID_DT_REPORT, ss, rsize);
  if (0 > ret) {
    dbg_hid("reading report descriptor failed\n");
    kfree(ss);
    goto err;
  }
  ret = hid_parse_report(ystep, ss, rsize);
  kfree(ss);
  if (ret) {
    dbg_hid("parsing report descriptor failed\n");
    goto err;
  }
  ystep->quirks |= quirks;
  return 0;
err:
  return ret;
}