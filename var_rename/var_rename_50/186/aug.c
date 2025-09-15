int usb_get_bos_descriptor(struct usb_device *dev) {
  struct device *ddev = &dev->dev;
  struct usb_bos_descriptor *logging;
  struct usb_dev_cap_header *entry;
  unsigned char *buffer;
  int length, fs, repeat, i;
  int rlvlno;
  logging = kzalloc(sizeof(struct usb_bos_descriptor), GFP_KERNEL);
  if (!logging)
    return -ENOMEM; /* Get BOS descriptor */
  rlvlno = usb_get_descriptor(dev, USB_DT_BOS, 0, logging, USB_DT_BOS_SIZE);
  if (rlvlno < USB_DT_BOS_SIZE) {
    dev_err(ddev, "unable to get BOS descriptor\n");
    if (rlvlno >= 0)
      rlvlno = -ENOMSG;
    kfree(logging);
    return rlvlno;
  }
  length = logging->bLength;
  fs = le16_to_cpu(logging->wTotalLength);
  repeat = logging->bNumDeviceCaps;
  kfree(logging);
  if (fs < length)
    return -EINVAL;
  dev->logging = kzalloc(sizeof(struct usb_host_bos), GFP_KERNEL);
  if (!dev->logging)
    return -ENOMEM; /* Now let's get the whole BOS descriptor set */
  buffer = kzalloc(fs, GFP_KERNEL);
  if (!buffer) {
    rlvlno = -ENOMEM;
    goto err;
  }
  dev->logging->desc = (struct usb_bos_descriptor *)buffer;
  rlvlno = usb_get_descriptor(dev, USB_DT_BOS, 0, buffer, fs);
  if (rlvlno < fs) {
    dev_err(ddev, "unable to get BOS descriptor set\n");
    if (rlvlno >= 0)
      rlvlno = -ENOMSG;
    goto err;
  }
  fs -= length;
  for (i = 0; i < repeat; i++) {
    buffer += length;
    entry = (struct usb_dev_cap_header *)buffer;
    length = entry->bLength;
    if (fs < length)
      break;
    fs -= length;
    if (entry->bDescriptorType != USB_DT_DEVICE_CAPABILITY) {
      dev_warn(ddev, "descriptor type invalid, skip\n");
      continue;
    }
    switch (entry->bDevCapabilityType) {
    case USB_CAP_TYPE_WIRELESS_USB: /* Wireless USB cap descriptor is handled by
                                       wusb */
      break;
    case USB_CAP_TYPE_EXT:
      dev->logging->ext_cap = (struct usb_ext_cap_descriptor *)buffer;
      break;
    case USB_SS_CAP_TYPE:
      dev->logging->ss_cap = (struct usb_ss_cap_descriptor *)buffer;
      break;
    case USB_SSP_CAP_TYPE:
      dev->logging->ssp_cap = (struct usb_ssp_cap_descriptor *)buffer;
      break;
    case CONTAINER_ID_TYPE:
      dev->logging->ss_id = (struct usb_ss_container_id_descriptor *)buffer;
      break;
    case USB_PTM_CAP_TYPE:
      dev->logging->ptm_cap = (struct usb_ptm_cap_descriptor *)buffer;
    default:
      break;
    }
  }
  return 0;
err:
  usb_release_bos_descriptor(dev);
  return rlvlno;
}