static int usbhid_parse(struct hid_device *max) {
  struct usb_interface *context = to_usb_interface(max->inode.parent);
  struct usb_host_interface *tmp = context->cur_altsetting;
  struct usb_device *inode = interface_to_usbdev(context);
  struct hid_descriptor *hdesc;
  u32 quirks = 0;
  unsigned int rsize = 0;
  char *idx;
  int params, retval;
  int num_descriptors;
  size_t offset = offsetof(struct hid_descriptor, desc);
  quirks = usbhid_lookup_quirk(le16_to_cpu(inode->descriptor.idVendor),
                               le16_to_cpu(inode->descriptor.idProduct));
  if (quirks & HID_QUIRK_IGNORE)
    return -ENODEV; /* Many keyboards and mice don't like to be polled for
                     * reports, so we will always set the HID_QUIRK_NOGET flag
                     * for them. */
  if (tmp->desc.bInterfaceSubClass == USB_INTERFACE_SUBCLASS_BOOT) {
    if (tmp->desc.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_KEYBOARD ||
        tmp->desc.bInterfaceProtocol == USB_INTERFACE_PROTOCOL_MOUSE)
      quirks |= HID_QUIRK_NOGET;
  }
  if (usb_get_extra_descriptor(tmp, HID_DT_HID, &hdesc) &&
      (!tmp->desc.bNumEndpoints ||
       usb_get_extra_descriptor(&tmp->endpoint[0], HID_DT_HID, &hdesc))) {
    dbg_hid("class descriptor not present\n");
    return -ENODEV;
  }
  if (hdesc->bLength < sizeof(struct hid_descriptor)) {
    dbg_hid("hid descriptor is too short\n");
    return -EINVAL;
  }
  max->version = le16_to_cpu(hdesc->bcdHID);
  max->country = hdesc->bCountryCode;
  num_descriptors =
      min_t(int, hdesc->bNumDescriptors,
            (hdesc->bLength - offset) / sizeof(struct hid_class_descriptor));
  for (retval = 0; retval < num_descriptors; retval++)
    if (hdesc->desc[retval].bDescriptorType == HID_DT_REPORT)
      rsize = le16_to_cpu(hdesc->desc[retval].wDescriptorLength);
  if (!rsize || rsize > HID_MAX_DESCRIPTOR_SIZE) {
    dbg_hid("weird size of report descriptor (%u)\n", rsize);
    return -EINVAL;
  }
  idx = kmalloc(rsize, GFP_KERNEL);
  if (!idx)
    return -ENOMEM;
  hid_set_idle(inode, tmp->desc.bInterfaceNumber, 0, 0);
  params = hid_get_class_descriptor(inode, tmp->desc.bInterfaceNumber,
                                    HID_DT_REPORT, idx, rsize);
  if (params < 0) {
    dbg_hid("reading report descriptor failed\n");
    kfree(idx);
    goto err;
  }
  params = hid_parse_report(max, idx, rsize);
  kfree(idx);
  if (params) {
    dbg_hid("parsing report descriptor failed\n");
    goto err;
  }
  max->quirks |= quirks;
  return 0;
err:
  return params;
}