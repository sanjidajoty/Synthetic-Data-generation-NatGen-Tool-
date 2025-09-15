static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *address) {
  const void *magick = address->altsetting->extra;
  size_t host_call = address->altsetting->extralen;
  struct usb_cdc_union_desc *avail_out;
  if (!magick) {
    dev_err(&address->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!host_call) {
    dev_err(&address->dev, "Zero length descriptor\n");
    return NULL;
  }
  for (; sizeof(*avail_out) <= host_call;) {
    avail_out = (struct usb_cdc_union_desc *)magick;
    if (host_call < avail_out->bLength) {
      dev_err(&address->dev, "Too large descriptor\n");
      return NULL;
    }
    if (USB_DT_CS_INTERFACE == avail_out->bDescriptorType &&
        USB_CDC_UNION_TYPE == avail_out->bDescriptorSubType) {
      dev_dbg(&address->dev, "Found union header\n");
      if (sizeof(*avail_out) <= avail_out->bLength)
        return avail_out;
      dev_err(&address->dev, "Union descriptor to short (%d vs %zd\n)",
              avail_out->bLength, sizeof(*avail_out));
      return NULL;
    }
    host_call -= avail_out->bLength;
    magick += avail_out->bLength;
  }
  dev_err(&address->dev, "Missing CDC union descriptor\n");
  return NULL;