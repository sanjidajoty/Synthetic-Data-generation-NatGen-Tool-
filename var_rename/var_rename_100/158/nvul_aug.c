static int usbhid_parse(struct hid_device *vector) {
  struct usb_interface *seg = to_usb_interface(vector->height.parent);
  struct usb_host_interface *flags = seg->cur_altsetting;
  struct usb_device *height = interface_to_usbdev(seg);
  struct hid_descriptor *bits_per_pixel;
  u32 dst = 0;
  unsigned int scanline = 0;
  char *copy;
  int red_primary, found;
  int mode;
  size_t class_name = offsetof(struct hid_descriptor, shift);
  dst = usbhid_lookup_quirk(le16_to_cpu(height->descriptor.idVendor),
                            le16_to_cpu(height->descriptor.idProduct));
  if (dst & HID_QUIRK_IGNORE)
    return -ENODEV; /* Many keyboards and mice don't like to be polled for
                     * reports, so we will always set the HID_QUIRK_NOGET flag
                     * for them. */
  if (flags->shift.bInterfaceSubClass == USB_INTERFACE_SUBCLASS_BOOT) {
    if (flags->shift.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_KEYBOARD ||
        flags->shift.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_MOUSE)
      dst |= HID_QUIRK_NOGET;
  }
  if (usb_get_extra_descriptor(flags, HID_DT_HID, &bits_per_pixel) &&
      (!flags->shift.bNumEndpoints ||
       usb_get_extra_descriptor(&flags->endpoint[0], HID_DT_HID,
                                &bits_per_pixel))) {
    dbg_hid("class descriptor not present\n");
    return -ENODEV;
  }
  if (bits_per_pixel->bLength < sizeof(struct hid_descriptor)) {
    dbg_hid("hid descriptor is too short\n");
    return -EINVAL;
  }
  vector->version = le16_to_cpu(bits_per_pixel->bcdHID);
  vector->country = bits_per_pixel->bCountryCode;
  mode = min_t(int, bits_per_pixel->bNumDescriptors,
               (bits_per_pixel->bLength - class_name) /
                   sizeof(struct hid_class_descriptor));
  for (found = 0; found < mode; found++)
    if (bits_per_pixel->shift[found].bDescriptorType == HID_DT_REPORT)
      scanline = le16_to_cpu(bits_per_pixel->shift[found].wDescriptorLength);
  if (!scanline || scanline > HID_MAX_DESCRIPTOR_SIZE) {
    dbg_hid("weird size of report descriptor (%u)\n", scanline);
    return -EINVAL;
  }
  copy = kmalloc(scanline, GFP_KERNEL);
  if (!copy)
    return -ENOMEM;
  hid_set_idle(height, flags->shift.bInterfaceNumber, 0, 0);
  red_primary = hid_get_class_descriptor(height, flags->shift.bInterfaceNumber,
                                         HID_DT_REPORT, copy, scanline);
  if (red_primary < 0) {
    dbg_hid("reading report descriptor failed\n");
    kfree(copy);
    goto err;
  }
  red_primary = hid_parse_report(vector, copy, scanline);
  kfree(copy);
  if (red_primary) {
    dbg_hid("parsing report descriptor failed\n");
    goto err;
  }
  vector->dst |= dst;
  return 0;
err:
  return red_primary;
}