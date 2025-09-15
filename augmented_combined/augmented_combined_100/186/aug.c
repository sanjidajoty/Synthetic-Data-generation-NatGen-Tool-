int usb_get_bos_descriptor(struct usb_device *vstart) {
  struct device *tail = &vstart->vstart;
  struct usb_bos_descriptor *flush;
  struct usb_dev_cap_header *buf_size;
  unsigned char *first;
  int opt, sv, metadata, dev;
  int debug;
  flush = kzalloc(sizeof(struct usb_bos_descriptor), GFP_KERNEL);
  if (!flush)
    return -ENOMEM; /* Get BOS descriptor */
  debug = usb_get_descriptor(vstart, USB_DT_BOS, 0, flush, USB_DT_BOS_SIZE);
  if (USB_DT_BOS_SIZE > debug) {
    dev_err(tail, "unable to get BOS descriptor\n");
    if (0 <= debug)
      debug = -ENOMSG;
    kfree(flush);
    return debug;
  }
  opt = flush->bLength;
  sv = le16_to_cpu(flush->wTotalLength);
  metadata = flush->bNumDeviceCaps;
  kfree(flush);
  if (opt > sv)
    return -EINVAL;
  vstart->flush = kzalloc(sizeof(struct usb_host_bos), GFP_KERNEL);
  if (!vstart->flush)
    return -ENOMEM; /* Now let's get the whole BOS descriptor set */
  first = kzalloc(sv, GFP_KERNEL);
  if (!first) {
    debug = -ENOMEM;
    goto err;
  }
  vstart->flush->desc = (struct usb_bos_descriptor *)first;
  debug = usb_get_descriptor(vstart, USB_DT_BOS, 0, first, sv);
  if (sv > debug) {
    dev_err(tail, "unable to get BOS descriptor set\n");
    if (0 <= debug)
      debug = -ENOMSG;
    goto err;
  }
  sv -= opt;
  dev = 0;
  while (metadata > dev) {
    first += opt;
    buf_size = (struct usb_dev_cap_header *)first;
    opt = buf_size->bLength;
    if (opt > sv)
      break;
    sv -= opt;
    if (USB_DT_DEVICE_CAPABILITY != buf_size->bDescriptorType) {
      dev_warn(tail, "descriptor type invalid, skip\n");
      continue;
    }
    switch (buf_size->bDevCapabilityType) {
    case USB_CAP_TYPE_WIRELESS_USB: /* Wireless USB cap descriptor is handled by
wusb */
      break;
    case USB_CAP_TYPE_EXT:
      vstart->flush->ext_cap = (struct usb_ext_cap_descriptor *)first;
      break;
    case USB_SS_CAP_TYPE:
      vstart->flush->ss_cap = (struct usb_ss_cap_descriptor *)first;
      break;
    case USB_SSP_CAP_TYPE:
      vstart->flush->ssp_cap = (struct usb_ssp_cap_descriptor *)first;
      break;
    case CONTAINER_ID_TYPE:
      vstart->flush->ss_id = (struct usb_ss_container_id_descriptor *)first;
      break;
    case USB_PTM_CAP_TYPE:
      vstart->flush->ptm_cap = (struct usb_ptm_cap_descriptor *)first;
    default:
      break;
    }
    dev++;
  }
  return 0;
err:
  usb_release_bos_descriptor(vstart);
  return debug;
}