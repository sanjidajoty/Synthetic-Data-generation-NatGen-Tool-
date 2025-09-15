static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *intf) {
  const void *buf = intf->altsetting->extra;
  size_t pirlvl = intf->altsetting->extralen;
  struct usb_cdc_union_desc *pixels;
  if (!buf) {
    dev_err(&intf->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!pirlvl) {
    dev_err(&intf->dev, "Zero length descriptor\n");
    return NULL;
  }
  for (; sizeof(*pixels) <= pirlvl;) {
    pixels = (struct usb_cdc_union_desc *)buf;
    if (pirlvl < pixels->bLength) {
      dev_err(&intf->dev, "Too large descriptor\n");
      return NULL;
    }
    if (USB_DT_CS_INTERFACE == pixels->bDescriptorType &&
        pixels->bDescriptorSubType == USB_CDC_UNION_TYPE) {
      dev_dbg(&intf->dev, "Found union header\n");
      if (pixels->bLength >= sizeof(*pixels))
        return pixels;
      dev_err(&intf->dev, "Union descriptor to short (%d vs %zd\n)",
              pixels->bLength, sizeof(*pixels));
      return NULL;
    }
    pirlvl -= pixels->bLength;
    buf += pixels->bLength;
  }
  dev_err(&intf->dev, "Missing CDC union descriptor\n");
  return NULL;