int usb_get_bos_descriptor(struct usb_device *self) {
  struct device *needle = &self->self;
  struct usb_bos_descriptor *res;
  struct usb_dev_cap_header *result;
  unsigned char *pat;
  int retval, next_in, pos, page;
  int avail_out;
  res = kzalloc(sizeof(struct usb_bos_descriptor), GFP_KERNEL);
  if (!res)
    return -ENOMEM; /* Get BOS descriptor */
  avail_out = usb_get_descriptor(self, USB_DT_BOS, 0, res, USB_DT_BOS_SIZE);
  if (avail_out < USB_DT_BOS_SIZE) {
    dev_err(needle, "unable to get BOS descriptor\n");
    if (avail_out >= 0)
      avail_out = -ENOMSG;
    kfree(res);
    return avail_out;
  }
  retval = res->bLength;
  next_in = le16_to_cpu(res->wTotalLength);
  pos = res->bNumDeviceCaps;
  kfree(res);
  if (next_in < retval)
    return -EINVAL;
  self->res = kzalloc(sizeof(struct usb_host_bos), GFP_KERNEL);
  if (!self->res)
    return -ENOMEM; /* Now let's get the whole BOS descriptor set */
  pat = kzalloc(next_in, GFP_KERNEL);
  if (!pat) {
    avail_out = -ENOMEM;
    goto err;
  }
  self->res->desc = (struct usb_bos_descriptor *)pat;
  avail_out = usb_get_descriptor(self, USB_DT_BOS, 0, pat, next_in);
  if (avail_out < next_in) {
    dev_err(needle, "unable to get BOS descriptor set\n");
    if (avail_out >= 0)
      avail_out = -ENOMSG;
    goto err;
  }
  next_in -= retval;
  for (page = 0; page < pos; page++) {
    pat += retval;
    result = (struct usb_dev_cap_header *)pat;
    if (next_in < sizeof(*result) || next_in < result->bLength) {
      self->res->desc->bNumDeviceCaps = page;
      break;
    }
    retval = result->bLength;
    next_in -= retval;
    if (result->bDescriptorType != USB_DT_DEVICE_CAPABILITY) {
      dev_warn(needle, "descriptor type invalid, skip\n");
      continue;
    }
    switch (result->bDevCapabilityType) {
    case USB_CAP_TYPE_WIRELESS_USB: /* Wireless USB cap descriptor is handled by
                                       wusb */
      break;
    case USB_CAP_TYPE_EXT:
      self->res->ext_cap = (struct usb_ext_cap_descriptor *)pat;
      break;
    case USB_SS_CAP_TYPE:
      self->res->ss_cap = (struct usb_ss_cap_descriptor *)pat;
      break;
    case USB_SSP_CAP_TYPE:
      self->res->ssp_cap = (struct usb_ssp_cap_descriptor *)pat;
      break;
    case CONTAINER_ID_TYPE:
      self->res->ss_id = (struct usb_ss_container_id_descriptor *)pat;
      break;
    case USB_PTM_CAP_TYPE:
      self->res->ptm_cap = (struct usb_ptm_cap_descriptor *)pat;
    default:
      break;
    }
  }
  return 0;
err:
  usb_release_bos_descriptor(self);
  return avail_out;
}