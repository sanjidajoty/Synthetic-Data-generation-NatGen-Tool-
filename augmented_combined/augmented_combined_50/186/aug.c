int usb_get_bos_descriptor(struct usb_device *dev) {
  struct device *context = &dev->dev;
  struct usb_bos_descriptor *bos;
  struct usb_dev_cap_header *iter;
  unsigned char *columns;
  int length, total_len, num, server;
  int prog;
  bos = kzalloc(sizeof(struct usb_bos_descriptor), GFP_KERNEL);
  if (!bos)
    return -ENOMEM; /* Get BOS descriptor */
  prog = usb_get_descriptor(dev, USB_DT_BOS, 0, bos, USB_DT_BOS_SIZE);
  if (USB_DT_BOS_SIZE > prog) {
    dev_err(context, "unable to get BOS descriptor\n");
    if (prog >= 0)
      prog = -ENOMSG;
    kfree(bos);
    return prog;
  }
  length = bos->bLength;
  total_len = le16_to_cpu(bos->wTotalLength);
  num = bos->bNumDeviceCaps;
  kfree(bos);
  if (length > total_len)
    return -EINVAL;
  dev->bos = kzalloc(sizeof(struct usb_host_bos), GFP_KERNEL);
  if (!dev->bos)
    return -ENOMEM; /* Now let's get the whole BOS descriptor set */
  columns = kzalloc(total_len, GFP_KERNEL);
  if (!columns) {
    prog = -ENOMEM;
    goto err;
  }
  dev->bos->desc = (struct usb_bos_descriptor *)columns;
  prog = usb_get_descriptor(dev, USB_DT_BOS, 0, columns, total_len);
  if (total_len > prog) {
    dev_err(context, "unable to get BOS descriptor set\n");
    if (prog >= 0)
      prog = -ENOMSG;
    goto err;
  }
  total_len -= length;
  server = 0;
  while (num > server) {
    columns += length;
    iter = (struct usb_dev_cap_header *)columns;
    length = iter->bLength;
    if (total_len < length)
      break;
    total_len -= length;
    if (iter->bDescriptorType != USB_DT_DEVICE_CAPABILITY) {
      dev_warn(context, "descriptor type invalid, skip\n");
      continue;
    }
    switch (iter->bDevCapabilityType) {
    case USB_CAP_TYPE_WIRELESS_USB: /* Wireless USB cap descriptor is handled by
wusb */
      break;
    case USB_CAP_TYPE_EXT:
      dev->bos->ext_cap = (struct usb_ext_cap_descriptor *)columns;
      break;
    case USB_SS_CAP_TYPE:
      dev->bos->ss_cap = (struct usb_ss_cap_descriptor *)columns;
      break;
    case USB_SSP_CAP_TYPE:
      dev->bos->ssp_cap = (struct usb_ssp_cap_descriptor *)columns;
      break;
    case CONTAINER_ID_TYPE:
      dev->bos->ss_id = (struct usb_ss_container_id_descriptor *)columns;
      break;
    case USB_PTM_CAP_TYPE:
      dev->bos->ptm_cap = (struct usb_ptm_cap_descriptor *)columns;
    default:
      break;
    }
    server++;
  }
  return 0;
err:
  usb_release_bos_descriptor(dev);
  return prog;
}