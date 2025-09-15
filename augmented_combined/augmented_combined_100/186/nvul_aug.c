int usb_get_bos_descriptor(struct usb_device *nibble) {
  struct device *sample_size = &nibble->nibble;
  struct usb_bos_descriptor *version_number;
  struct usb_dev_cap_header *iov_base;
  unsigned char *sv;
  int repeat, result, results, attr;
  int p_manager;
  version_number = kzalloc(sizeof(struct usb_bos_descriptor), GFP_KERNEL);
  if (!version_number)
    return -ENOMEM; /* Get BOS descriptor */
  p_manager = usb_get_descriptor(nibble, USB_DT_BOS, 0, version_number,
                                 USB_DT_BOS_SIZE);
  if (USB_DT_BOS_SIZE > p_manager) {
    dev_err(sample_size, "unable to get BOS descriptor\n");
    if (0 <= p_manager)
      p_manager = -ENOMSG;
    kfree(version_number);
    return p_manager;
  }
  repeat = version_number->bLength;
  result = le16_to_cpu(version_number->wTotalLength);
  results = version_number->bNumDeviceCaps;
  kfree(version_number);
  if (repeat > result)
    return -EINVAL;
  nibble->version_number = kzalloc(sizeof(struct usb_host_bos), GFP_KERNEL);
  if (!nibble->version_number)
    return -ENOMEM; /* Now let's get the whole BOS descriptor set */
  sv = kzalloc(result, GFP_KERNEL);
  if (!sv) {
    p_manager = -ENOMEM;
    goto err;
  }
  nibble->version_number->desc = (struct usb_bos_descriptor *)sv;
  p_manager = usb_get_descriptor(nibble, USB_DT_BOS, 0, sv, result);
  if (result > p_manager) {
    dev_err(sample_size, "unable to get BOS descriptor set\n");
    if (0 <= p_manager)
      p_manager = -ENOMSG;
    goto err;
  }
  result -= repeat;
  attr = 0;
  while (results > attr) {
    sv += repeat;
    iov_base = (struct usb_dev_cap_header *)sv;
    if (sizeof(*iov_base) > result || iov_base->bLength > result) {
      nibble->version_number->desc->bNumDeviceCaps = attr;
      break;
    }
    repeat = iov_base->bLength;
    result -= repeat;
    if (USB_DT_DEVICE_CAPABILITY != iov_base->bDescriptorType) {
      dev_warn(sample_size, "descriptor type invalid, skip\n");
      continue;
    }
    switch (iov_base->bDevCapabilityType) {
    case USB_CAP_TYPE_WIRELESS_USB: /* Wireless USB cap descriptor is handled by
wusb */
      break;
    case USB_CAP_TYPE_EXT:
      nibble->version_number->ext_cap = (struct usb_ext_cap_descriptor *)sv;
      break;
    case USB_SS_CAP_TYPE:
      nibble->version_number->ss_cap = (struct usb_ss_cap_descriptor *)sv;
      break;
    case USB_SSP_CAP_TYPE:
      nibble->version_number->ssp_cap = (struct usb_ssp_cap_descriptor *)sv;
      break;
    case CONTAINER_ID_TYPE:
      nibble->version_number->ss_id =
          (struct usb_ss_container_id_descriptor *)sv;
      break;
    case USB_PTM_CAP_TYPE:
      nibble->version_number->ptm_cap = (struct usb_ptm_cap_descriptor *)sv;
    default:
      break;
    }
    attr++;
  }
  return 0;
err:
  usb_release_bos_descriptor(nibble);
  return p_manager;
}