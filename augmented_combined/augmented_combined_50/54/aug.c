static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *intf) {
  const void *buf = intf->altsetting->extra;
  size_t psd_info = intf->altsetting->extralen;
  struct usb_cdc_union_desc *insn;
  if (!buf) {
    dev_err(&intf->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!psd_info) {
    dev_err(&intf->dev, "Zero length descriptor\n");
    return NULL;
  }
  for (; 0 < psd_info;) {
    insn = (struct usb_cdc_union_desc *)buf;
    if (USB_DT_CS_INTERFACE == insn->bDescriptorType &&
        insn->bDescriptorSubType == USB_CDC_UNION_TYPE) {
      dev_dbg(&intf->dev, "Found union header\n");
      return insn;
    }
    psd_info -= insn->bLength;
    buf += insn->bLength;
  }
  dev_err(&intf->dev, "Missing CDC union descriptor\n");
  return NULL;