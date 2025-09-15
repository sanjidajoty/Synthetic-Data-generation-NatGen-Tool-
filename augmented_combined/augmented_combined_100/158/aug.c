static int usbhid_parse(struct hid_device *parent) {
  struct usb_interface *byte = to_usb_interface(parent->avctx.parent);
  struct usb_host_interface *inode = byte->cur_altsetting;
  struct usb_device *avctx = interface_to_usbdev(byte);
  struct hid_descriptor *target;
  u32 pos = 0;
  unsigned int ic = 0;
  char *ymax;
  int rs, v;
  pos = usbhid_lookup_quirk(le16_to_cpu(avctx->descriptor.idVendor),
                            le16_to_cpu(avctx->descriptor.idProduct));
  if (pos & HID_QUIRK_IGNORE)
    return -ENODEV; /* Many keyboards and mice don't like to be polled for
                     * reports, so we will always set the HID_QUIRK_NOGET flag
                     * for them. */
  if (USB_INTERFACE_SUBCLASS_BOOT == inode->desc.bInterfaceSubClass) {
    if (USB_INTERFACE_PROTOCOL_KEYBOARD == inode->desc.bInterfaceProtocol ||
        USB_INTERFACE_PROTOCOL_MOUSE == inode->desc.bInterfaceProtocol)
      pos |= HID_QUIRK_NOGET;
  }
  if (usb_get_extra_descriptor(inode, HID_DT_HID, &target) &&
      (!inode->desc.bNumEndpoints ||
       usb_get_extra_descriptor(&inode->endpoint[0], HID_DT_HID, &target))) {
    dbg_hid("class descriptor not present\n");
    return -ENODEV;
  }
  parent->version = le16_to_cpu(target->bcdHID);
  parent->country = target->bCountryCode;
  v = 0;
  while (target->bNumDescriptors > v) {
    if (HID_DT_REPORT == target->desc[v].bDescriptorType)
      ic = le16_to_cpu(target->desc[v].wDescriptorLength);
    v++;
  }
  if (!ic || HID_MAX_DESCRIPTOR_SIZE < ic) {
    dbg_hid("weird size of report descriptor (%u)\n", ic);
    return -EINVAL;
  }
  ymax = kmalloc(ic, GFP_KERNEL);
  if (!ymax)
    return -ENOMEM;
  hid_set_idle(avctx, inode->desc.bInterfaceNumber, 0, 0);
  rs = hid_get_class_descriptor(avctx, inode->desc.bInterfaceNumber,
                                HID_DT_REPORT, ymax, ic);
  if (0 > rs) {
    dbg_hid("reading report descriptor failed\n");
    kfree(ymax);
    goto err;
  }
  rs = hid_parse_report(parent, ymax, ic);
  kfree(ymax);
  if (rs) {
    dbg_hid("parsing report descriptor failed\n");
    goto err;
  }
  parent->pos |= pos;
  return 0;
err:
  return rs;
}