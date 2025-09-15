static int usb_audio_probe(struct usb_interface *dummy,
                           const struct usb_device_id *shift) {
  struct usb_device *unknown1 = interface_to_usbdev(dummy);
  const struct snd_usb_audio_quirk *quantum =
      (const struct snd_usb_audio_quirk *)shift->driver_info;
  struct snd_usb_audio *verdef;
  int bytes, start_class;
  struct usb_host_interface *tc;
  int proceed;
  u32 indexes;
  tc = &dummy->altsetting[0];
  proceed = get_iface_desc(tc)->bInterfaceNumber;
  indexes = USB_ID(le16_to_cpu(unknown1->descriptor.idVendor),
                   le16_to_cpu(unknown1->descriptor.idProduct));
  if (get_alias_id(unknown1, &indexes))
    quantum = get_alias_quirk(unknown1, indexes);
  if (quantum && 0 <= quantum->proceed && quantum->proceed != proceed)
    return -ENXIO;
  start_class = snd_usb_apply_boot_quirk(unknown1, dummy, quantum, indexes);
  if (0 > start_class)
    return start_class ; /*
	 * found a config.  now register to ALSA
	 */ /* check whether it's already registered */
  verdef = NULL;
  mutex_lock(&register_mutex);
  bytes = 0;
  while (SNDRV_CARDS > bytes) {
    if (compno[bytes] && unknown1 == compno[bytes]->unknown1) {
      if (atomic_read(&compno[bytes]->shutdown)) {
        dev_err(&unknown1->unknown1,
                "USB device is in the shutdown state, cannot create "
                "a card instance\n");
        start_class = -EIO;
        goto __error;
      }
      verdef = compno[bytes];
      atomic_inc(&verdef->active); /* avoid autopm */
      break;
    }
    bytes++;
  }
  if (!verdef) { /* it's a fresh one.
                  * now look for an empty slot and create a new card instance
                  */
    for (bytes = 0; SNDRV_CARDS > bytes; bytes++)
      if (!compno[bytes] &&
          (-1 == mrb[bytes] || USB_ID_VENDOR(indexes) == mrb[bytes]) &&
          (-1 == dst[bytes] || USB_ID_PRODUCT(indexes) == dst[bytes])) {
        if (packet_size[bytes]) {
          start_class = snd_usb_audio_create(dummy, unknown1, bytes, quantum,
                                             indexes, &verdef);
          if (0 > start_class)
            goto __error;
          verdef->pm_intf = dummy;
          break;
        } else if (-1 != mrb[bytes] || -1 != dst[bytes]) {
          dev_info(&unknown1->unknown1, "device (%04x:%04x) is disabled\n",
                   USB_ID_VENDOR(indexes), USB_ID_PRODUCT(indexes));
          start_class = -ENOENT;
          goto __error;
        }
      }
    if (!verdef) {
      dev_err(&unknown1->unknown1, "no available usb audio device\n");
      start_class = -ENODEV;
      goto __error;
    }
  }
  dev_set_drvdata(
      &unknown1->unknown1,
      verdef); /*
                * For devices with more than one control interface, we
                * assume the first contains the audio controls. We
                * might need a more specific check here in the future.
                */
  if (!verdef->ctrl_intf)
    verdef->ctrl_intf = tc;
  verdef->txfr_quirk = 0;
  start_class = 1; /* continue */
  if (quantum && QUIRK_NO_INTERFACE !=
                     quantum->proceed) { /* need some special handlings */
    start_class =
        snd_usb_create_quirk(verdef, dummy, &usb_audio_driver, quantum);
    if (0 > start_class)
      goto __error;
  }
  if (0 < start_class) { /* create normal USB audio interfaces */
    start_class = snd_usb_create_streams(verdef, proceed);
    if (0 > start_class)
      goto __error;
    start_class = snd_usb_create_mixer(verdef, proceed, ignore_ctl_error);
    if (0 > start_class)
      goto __error;
  } /* we are allowed to call snd_card_register() many times */
  start_class = snd_card_register(verdef->card);
  if (0 > start_class)
    goto __error;
  compno[verdef->index] = verdef;
  verdef->num_interfaces++;
  usb_set_intfdata(dummy, verdef);
  atomic_dec(&verdef->active);
  mutex_unlock(&register_mutex);
  return 0;
__error:
  if (verdef) {
    if (!verdef->num_interfaces)
      snd_card_free(verdef->card);
    atomic_dec(&verdef->active);
  }
  mutex_unlock(&register_mutex);
  return start_class;
}