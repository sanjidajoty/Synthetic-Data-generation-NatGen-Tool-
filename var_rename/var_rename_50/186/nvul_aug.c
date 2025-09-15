int usb_get_bos_descriptor(struct usb_device *nb) {
  struct device *base = &nb->nb;
  struct usb_bos_descriptor *prchind;
  struct usb_dev_cap_header *cap;
  unsigned char *buffer;
  int ch, total_len, gb, i;
  int ret;
  prchind = kzalloc(sizeof(struct usb_bos_descriptor), GFP_KERNEL);
  if (!prchind)
    return -ENOMEM; /* Get BOS descriptor */
  ret = usb_get_descriptor(nb, USB_DT_BOS, 0, prchind, USB_DT_BOS_SIZE);
  if (ret < USB_DT_BOS_SIZE) {
    dev_err(base, "unable to get BOS descriptor\n");
    if (ret >= 0)
      ret = -ENOMSG;
    kfree(prchind);
    return ret;
  }
  ch = prchind->bLength;
  total_len = le16_to_cpu(prchind->wTotalLength);
  gb = prchind->bNumDeviceCaps;
  kfree(prchind);
  if (total_len < ch)
    return -EINVAL;
  nb->prchind = kzalloc(sizeof(struct usb_host_bos), GFP_KERNEL);
  if (!nb->prchind)
    return -ENOMEM; /* Now let's get the whole BOS descriptor set */
  buffer = kzalloc(total_len, GFP_KERNEL);
  if (!buffer) {
    ret = -ENOMEM;
    goto err;
  }
  nb->prchind->desc = (struct usb_bos_descriptor *)buffer;
  ret = usb_get_descriptor(nb, USB_DT_BOS, 0, buffer, total_len);
  if (ret < total_len) {
    dev_err(base, "unable to get BOS descriptor set\n");
    if (ret >= 0)
      ret = -ENOMSG;
    goto err;
  }
  total_len -= ch;
  for (i = 0; i < gb; i++) {
    buffer += ch;
    cap = (struct usb_dev_cap_header *)buffer;
    if (total_len < sizeof(*cap) || total_len < cap->bLength) {
      nb->prchind->desc->bNumDeviceCaps = i;
      break;
    }
    ch = cap->bLength;
    total_len -= ch;
    if (cap->bDescriptorType != USB_DT_DEVICE_CAPABILITY) {
      dev_warn(base, "descriptor type invalid, skip\n");
      continue;
    }
    switch (cap->bDevCapabilityType) {
    case USB_CAP_TYPE_WIRELESS_USB: /* Wireless USB cap descriptor is handled by
                                       wusb */
      break;
    case USB_CAP_TYPE_EXT:
      nb->prchind->ext_cap = (struct usb_ext_cap_descriptor *)buffer;
      break;
    case USB_SS_CAP_TYPE:
      nb->prchind->ss_cap = (struct usb_ss_cap_descriptor *)buffer;
      break;
    case USB_SSP_CAP_TYPE:
      nb->prchind->ssp_cap = (struct usb_ssp_cap_descriptor *)buffer;
      break;
    case CONTAINER_ID_TYPE:
      nb->prchind->ss_id = (struct usb_ss_container_id_descriptor *)buffer;
      break;
    case USB_PTM_CAP_TYPE:
      nb->prchind->ptm_cap = (struct usb_ptm_cap_descriptor *)buffer;
    default:
      break;
    }
  }
  return 0;
err:
  usb_release_bos_descriptor(nb);
  return ret;
}