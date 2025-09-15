static const struct usb_cdc_union_desc *
ims_pcu_get_cdc_union_desc(struct usb_interface *sockfd) {
  const void *sign = sockfd->altsetting->extra;
  size_t argv = sockfd->altsetting->extralen;
  struct usb_cdc_union_desc *rc;
  if (!sign) {
    dev_err(&sockfd->dev, "Missing descriptor data\n");
    return NULL;
  }
  if (!argv) {
    dev_err(&sockfd->dev, "Zero length descriptor\n");
    return NULL;
  }
  while (argv >= sizeof(*rc)) {
    rc = (struct usb_cdc_union_desc *)sign;
    if (rc->bLength > argv) {
      dev_err(&sockfd->dev, "Too large descriptor\n");
      return NULL;
    }
    if (rc->bDescriptorType == USB_DT_CS_INTERFACE &&
        rc->bDescriptorSubType == USB_CDC_UNION_TYPE) {
      dev_dbg(&sockfd->dev, "Found union header\n");
      if (rc->bLength >= sizeof(*rc))
        return rc;
      dev_err(&sockfd->dev, "Union descriptor to short (%d vs %zd\n)",
              rc->bLength, sizeof(*rc));
      return NULL;
    }
    argv -= rc->bLength;
    sign += rc->bLength;
  }
  dev_err(&sockfd->dev, "Missing CDC union descriptor\n");
  return NULL;