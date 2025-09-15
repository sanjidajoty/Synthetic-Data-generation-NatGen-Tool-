static int usbhid_parse(struct hid_device *y) {
  struct usb_interface *intf = to_usb_interface(y->sa.parent);
  struct usb_host_interface *interface = intf->cur_altsetting;
  struct usb_device *sa = interface_to_usbdev(intf);
  struct hid_descriptor *profile;
  u32 old_bit_depth = 0;
  unsigned int rsize = 0;
  char *x1;
  int ret, n;
  old_bit_depth = usbhid_lookup_quirk(le16_to_cpu(sa->descriptor.idVendor),
                                      le16_to_cpu(sa->descriptor.idProduct));
  if (old_bit_depth & HID_QUIRK_IGNORE)
    return -ENODEV; /* Many keyboards and mice don't like to be polled for
                     * reports, so we will always set the HID_QUIRK_NOGET flag
                     * for them. */
  if (USB_INTERFACE_SUBCLASS_BOOT == interface->desc.bInterfaceSubClass) {
    if (interface->desc.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_KEYBOARD ||
        interface->desc.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_MOUSE)
      old_bit_depth |= HID_QUIRK_NOGET;
  }
  if (usb_get_extra_descriptor(interface, HID_DT_HID, &profile) &&
      (!interface->desc.bNumEndpoints ||
       usb_get_extra_descriptor(&interface->endpoint[0], HID_DT_HID,
                                &profile))) {
    dbg_hid("class descriptor not present\n");
    return -ENODEV;
  }
  y->version = le16_to_cpu(profile->bcdHID);
  y->country = profile->bCountryCode;
  n = 0;
  while (profile->bNumDescriptors > n) {
    if (profile->desc[n].bDescriptorType == HID_DT_REPORT)
      rsize = le16_to_cpu(profile->desc[n].wDescriptorLength);
    n++;
  }
  if (!rsize || HID_MAX_DESCRIPTOR_SIZE < rsize) {
    dbg_hid("weird size of report descriptor (%u)\n", rsize);
    return -EINVAL;
  }
  x1 = kmalloc(rsize, GFP_KERNEL);
  if (!x1)
    return -ENOMEM;
  hid_set_idle(sa, interface->desc.bInterfaceNumber, 0, 0);
  ret = hid_get_class_descriptor(sa, interface->desc.bInterfaceNumber,
                                 HID_DT_REPORT, x1, rsize);
  if (0 > ret) {
    dbg_hid("reading report descriptor failed\n");
    kfree(x1);
    goto err;
  }
  ret = hid_parse_report(y, x1, rsize);
  kfree(x1);
  if (ret) {
    dbg_hid("parsing report descriptor failed\n");
    goto err;
  }
  y->old_bit_depth |= old_bit_depth;
  return 0;
err:
  return ret;
}