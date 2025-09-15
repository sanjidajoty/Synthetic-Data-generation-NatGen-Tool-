static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *intf) {
  const void *min = intf->altsetting->extra;
  size_t buflen = intf->altsetting->extralen;
  struct usb_cdc_union_desc *traits;
  if (!min) {
    dev_err(&intf->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!buflen) {
    dev_err(&intf->dev, "Zero length descriptor\n");
    return NULL;
  }
  while (buflen >= sizeof(*traits)) {
    traits = (struct usb_cdc_union_desc *)min;
    if (traits->bLength > buflen) {
      dev_err(&intf->dev, "Too large descriptor\n");
      return NULL;
    }
    if (traits->bDescriptorType == USB_DT_CS_INTERFACE &&
        traits->bDescriptorSubType == USB_CDC_UNION_TYPE) {
      dev_dbg(&intf->dev, "Found union header\n");
      if (traits->bLength >= sizeof(*traits))
        return traits;
      dev_err(&intf->dev, "Union descriptor to short (%d vs %zd\n)",
              traits->bLength, sizeof(*traits));
      return NULL;
    }
    buflen -= traits->bLength;
    min += traits->bLength;
  }
  dev_err(&intf->dev, "Missing CDC union descriptor\n");
  return NULL;