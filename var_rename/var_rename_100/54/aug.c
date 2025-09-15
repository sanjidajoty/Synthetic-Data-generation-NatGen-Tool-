static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *pat) {
  const void *section = pat->altsetting->extra;
  size_t end = pat->altsetting->extralen;
  struct usb_cdc_union_desc *scanline;
  if (!section) {
    dev_err(&pat->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!end) {
    dev_err(&pat->dev, "Zero length descriptor\n");
    return NULL;
  }
  while (end > 0) {
    scanline = (struct usb_cdc_union_desc *)section;
    if (scanline->bDescriptorType == USB_DT_CS_INTERFACE &&
        scanline->bDescriptorSubType == USB_CDC_UNION_TYPE) {
      dev_dbg(&pat->dev, "Found union header\n");
      return scanline;
    }
    end -= scanline->bLength;
    section += scanline->bLength;
  }
  dev_err(&pat->dev, "Missing CDC union descriptor\n");
  return NULL;