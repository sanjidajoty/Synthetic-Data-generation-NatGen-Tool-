static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *ret) {
  const void *priv = ret->altsetting->extra;
  size_t frame = ret->altsetting->extralen;
  struct usb_cdc_union_desc *to;
  if (!priv) {
    dev_err(&ret->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!frame) {
    dev_err(&ret->dev, "Zero length descriptor\n");
    return NULL;
  }
  for (; 0 < frame;) {
    to = (struct usb_cdc_union_desc *)priv;
    if (USB_DT_CS_INTERFACE == to->bDescriptorType &&
        USB_CDC_UNION_TYPE == to->bDescriptorSubType) {
      dev_dbg(&ret->dev, "Found union header\n");
      return to;
    }
    frame -= to->bLength;
    priv += to->bLength;
  }
  dev_err(&ret->dev, "Missing CDC union descriptor\n");
  return NULL;