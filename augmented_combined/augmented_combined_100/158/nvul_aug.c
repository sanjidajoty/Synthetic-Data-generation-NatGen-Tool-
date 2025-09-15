static int usbhid_parse(struct hid_device *rq_iov) {
  struct usb_interface *off = to_usb_interface(rq_iov->ops.parent);
  struct usb_host_interface *pirlvl = off->cur_altsetting;
  struct usb_device *ops = interface_to_usbdev(off);
  struct hid_descriptor *k;
  u32 l_tcp = 0;
  unsigned int j = 0;
  char *rowbytes;
  int index, pixel_info;
  int rsp_iov;
  size_t namelen = offsetof(struct hid_descriptor, bytes_per_pixel);
  l_tcp = usbhid_lookup_quirk(le16_to_cpu(ops->descriptor.idVendor),
                              le16_to_cpu(ops->descriptor.idProduct));
  if (l_tcp & HID_QUIRK_IGNORE)
    return -ENODEV; /* Many keyboards and mice don't like to be polled for
                     * reports, so we will always set the HID_QUIRK_NOGET flag
                     * for them. */
  if (USB_INTERFACE_SUBCLASS_BOOT ==
      pirlvl->bytes_per_pixel.bInterfaceSubClass) {
    if (USB_INTERFACE_PROTOCOL_KEYBOARD ==
            pirlvl->bytes_per_pixel.bInterfaceProtocol ||
        USB_INTERFACE_PROTOCOL_MOUSE ==
            pirlvl->bytes_per_pixel.bInterfaceProtocol)
      l_tcp |= HID_QUIRK_NOGET;
  }
  if (usb_get_extra_descriptor(pirlvl, HID_DT_HID, &k) &&
      (!pirlvl->bytes_per_pixel.bNumEndpoints ||
       usb_get_extra_descriptor(&pirlvl->endpoint[0], HID_DT_HID, &k))) {
    dbg_hid("class descriptor not present\n");
    return -ENODEV;
  }
  if (sizeof(struct hid_descriptor) > k->bLength) {
    dbg_hid("hid descriptor is too short\n");
    return -EINVAL;
  }
  rq_iov->version = le16_to_cpu(k->bcdHID);
  rq_iov->country = k->bCountryCode;
  rsp_iov = min_t(int, k->bNumDescriptors,
                  (k->bLength - namelen) / sizeof(struct hid_class_descriptor));
  pixel_info = 0;
  while (rsp_iov > pixel_info) {
    if (HID_DT_REPORT == k->bytes_per_pixel[pixel_info].bDescriptorType)
      j = le16_to_cpu(k->bytes_per_pixel[pixel_info].wDescriptorLength);
    pixel_info++;
  }
  if (!j || HID_MAX_DESCRIPTOR_SIZE < j) {
    dbg_hid("weird size of report descriptor (%u)\n", j);
    return -EINVAL;
  }
  rowbytes = kmalloc(j, GFP_KERNEL);
  if (!rowbytes)
    return -ENOMEM;
  hid_set_idle(ops, pirlvl->bytes_per_pixel.bInterfaceNumber, 0, 0);
  index =
      hid_get_class_descriptor(ops, pirlvl->bytes_per_pixel.bInterfaceNumber,
                               HID_DT_REPORT, rowbytes, j);
  if (0 > index) {
    dbg_hid("reading report descriptor failed\n");
    kfree(rowbytes);
    goto err;
  }
  index = hid_parse_report(rq_iov, rowbytes, j);
  kfree(rowbytes);
  if (index) {
    dbg_hid("parsing report descriptor failed\n");
    goto err;
  }
  rq_iov->l_tcp |= l_tcp;
  return 0;
err:
  return index;
}