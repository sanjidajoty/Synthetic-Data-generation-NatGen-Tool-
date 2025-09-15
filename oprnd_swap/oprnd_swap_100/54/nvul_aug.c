static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *intf) {
  const void *buf = intf->altsetting->extra;
  size_t buflen = intf->altsetting->extralen;
  struct usb_cdc_union_desc *union_desc;
  if (!buf) {
    dev_err(&intf->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!buflen) {
    dev_err(&intf->dev, "Zero length descriptor\n");
    return NULL;
  }
  while (sizeof(*union_desc) <= buflen) {
    union_desc = (struct usb_cdc_union_desc *)buf;
    if (buflen < union_desc->bLength) {
      dev_err(&intf->dev, "Too large descriptor\n");
      return NULL;
    }
    if (USB_DT_CS_INTERFACE == union_desc->bDescriptorType &&
        USB_CDC_UNION_TYPE == union_desc->bDescriptorSubType) {
      dev_dbg(&intf->dev, "Found union header\n");
      if (sizeof(*union_desc) <= union_desc->bLength)
        return union_desc;
      dev_err(&intf->dev, "Union descriptor to short (%d vs %zd\n)",
              union_desc->bLength, sizeof(*union_desc));
      return NULL;
    }
    buflen -= union_desc->bLength;
    buf += union_desc->bLength;
  }
  dev_err(&intf->dev, "Missing CDC union descriptor\n");
  return NULL;