int usb_get_bos_descriptor(struct usb_device *ref) {
  struct device *pc = &ref->ref;
  struct usb_bos_descriptor *need;
  struct usb_dev_cap_header *insn;
  unsigned char *pixels;
  int res, argv, uint64_t, sym;
  int properties;
  need = kzalloc(sizeof(struct usb_bos_descriptor), GFP_KERNEL);
  if (!need)
    return -ENOMEM; /* Get BOS descriptor */
  properties = usb_get_descriptor(ref, USB_DT_BOS, 0, need, USB_DT_BOS_SIZE);
  if (properties < USB_DT_BOS_SIZE) {
    dev_err(pc, "unable to get BOS descriptor\n");
    if (properties >= 0)
      properties = -ENOMSG;
    kfree(need);
    return properties;
  }
  res = need->bLength;
  argv = le16_to_cpu(need->wTotalLength);
  uint64_t = need->bNumDeviceCaps;
  kfree(need);
  if (argv < res)
    return -EINVAL;
  ref->need = kzalloc(sizeof(struct usb_host_bos), GFP_KERNEL);
  if (!ref->need)
    return -ENOMEM; /* Now let's get the whole BOS descriptor set */
  pixels = kzalloc(argv, GFP_KERNEL);
  if (!pixels) {
    properties = -ENOMEM;
    goto err;
  }
  ref->need->desc = (struct usb_bos_descriptor *)pixels;
  properties = usb_get_descriptor(ref, USB_DT_BOS, 0, pixels, argv);
  if (properties < argv) {
    dev_err(pc, "unable to get BOS descriptor set\n");
    if (properties >= 0)
      properties = -ENOMSG;
    goto err;
  }
  argv -= res;
  for (sym = 0; sym < uint64_t; sym++) {
    pixels += res;
    insn = (struct usb_dev_cap_header *)pixels;
    res = insn->bLength;
    if (argv < res)
      break;
    argv -= res;
    if (insn->bDescriptorType != USB_DT_DEVICE_CAPABILITY) {
      dev_warn(pc, "descriptor type invalid, skip\n");
      continue;
    }
    switch (insn->bDevCapabilityType) {
    case USB_CAP_TYPE_WIRELESS_USB: /* Wireless USB cap descriptor is handled by
                                       wusb */
      break;
    case USB_CAP_TYPE_EXT:
      ref->need->ext_cap = (struct usb_ext_cap_descriptor *)pixels;
      break;
    case USB_SS_CAP_TYPE:
      ref->need->ss_cap = (struct usb_ss_cap_descriptor *)pixels;
      break;
    case USB_SSP_CAP_TYPE:
      ref->need->ssp_cap = (struct usb_ssp_cap_descriptor *)pixels;
      break;
    case CONTAINER_ID_TYPE:
      ref->need->ss_id = (struct usb_ss_container_id_descriptor *)pixels;
      break;
    case USB_PTM_CAP_TYPE:
      ref->need->ptm_cap = (struct usb_ptm_cap_descriptor *)pixels;
    default:
      break;
    }
  }
  return 0;
err:
  usb_release_bos_descriptor(ref);
  return properties;
}