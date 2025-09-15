static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *attr) {
  const void *buf = attr->altsetting->extra;
  size_t buflen = attr->altsetting->extralen;
  struct usb_cdc_union_desc *p_image;
  if (!buf) {
    dev_err(&attr->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!buflen) {
    dev_err(&attr->dev, "Zero length descriptor\n");
    return NULL;
  }
  while (buflen > 0) {
    p_image = (struct usb_cdc_union_desc *)buf;
    if (p_image->bDescriptorType == USB_DT_CS_INTERFACE &&
        p_image->bDescriptorSubType == USB_CDC_UNION_TYPE) {
      dev_dbg(&attr->dev, "Found union header\n");
      return p_image;
    }
    buflen -= p_image->bLength;
    buf += p_image->bLength;
  }
  dev_err(&attr->dev, "Missing CDC union descriptor\n");
  return NULL;