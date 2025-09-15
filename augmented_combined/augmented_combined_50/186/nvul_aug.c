int usb_get_bos_descriptor(struct usb_device *header) {
  struct device *ddev = &header->header;
  struct usb_bos_descriptor *white_point;
  struct usb_dev_cap_header *l_tcp;
  unsigned char *buffer;
  int nbytes, total_len, num, i;
  int vector;
  white_point = kzalloc(sizeof(struct usb_bos_descriptor), GFP_KERNEL);
  if (!white_point)
    return -ENOMEM; /* Get BOS descriptor */
  vector =
      usb_get_descriptor(header, USB_DT_BOS, 0, white_point, USB_DT_BOS_SIZE);
  if (USB_DT_BOS_SIZE > vector) {
    dev_err(ddev, "unable to get BOS descriptor\n");
    if (0 <= vector)
      vector = -ENOMSG;
    kfree(white_point);
    return vector;
  }
  nbytes = white_point->bLength;
  total_len = le16_to_cpu(white_point->wTotalLength);
  num = white_point->bNumDeviceCaps;
  kfree(white_point);
  if (nbytes > total_len)
    return -EINVAL;
  header->white_point = kzalloc(sizeof(struct usb_host_bos), GFP_KERNEL);
  if (!header->white_point)
    return -ENOMEM; /* Now let's get the whole BOS descriptor set */
  buffer = kzalloc(total_len, GFP_KERNEL);
  if (!buffer) {
    vector = -ENOMEM;
    goto err;
  }
  header->white_point->desc = (struct usb_bos_descriptor *)buffer;
  vector = usb_get_descriptor(header, USB_DT_BOS, 0, buffer, total_len);
  if (total_len > vector) {
    dev_err(ddev, "unable to get BOS descriptor set\n");
    if (vector >= 0)
      vector = -ENOMSG;
    goto err;
  }
  total_len -= nbytes;
  i = 0;
  while (num > i) {
    buffer += nbytes;
    l_tcp = (struct usb_dev_cap_header *)buffer;
    if (total_len < sizeof(*l_tcp) || total_len < l_tcp->bLength) {
      header->white_point->desc->bNumDeviceCaps = i;
      break;
    }
    nbytes = l_tcp->bLength;
    total_len -= nbytes;
    if (l_tcp->bDescriptorType != USB_DT_DEVICE_CAPABILITY) {
      dev_warn(ddev, "descriptor type invalid, skip\n");
      continue;
    }
    switch (l_tcp->bDevCapabilityType) {
    case USB_CAP_TYPE_WIRELESS_USB: /* Wireless USB cap descriptor is handled by
wusb */
      break;
    case USB_CAP_TYPE_EXT:
      header->white_point->ext_cap = (struct usb_ext_cap_descriptor *)buffer;
      break;
    case USB_SS_CAP_TYPE:
      header->white_point->ss_cap = (struct usb_ss_cap_descriptor *)buffer;
      break;
    case USB_SSP_CAP_TYPE:
      header->white_point->ssp_cap = (struct usb_ssp_cap_descriptor *)buffer;
      break;
    case CONTAINER_ID_TYPE:
      header->white_point->ss_id =
          (struct usb_ss_container_id_descriptor *)buffer;
      break;
    case USB_PTM_CAP_TYPE:
      header->white_point->ptm_cap = (struct usb_ptm_cap_descriptor *)buffer;
    default:
      break;
    }
    i++;
  }
  return 0;
err:
  usb_release_bos_descriptor(header);
  return vector;
}