static int usb_audio_probe(struct usb_interface *unknown2,
                           const struct usb_device_id *bits) {
  struct usb_device *err = interface_to_usbdev(unknown2);
  const struct snd_usb_audio_quirk *tv =
      (const struct snd_usb_audio_quirk *)bits->driver_info;
  struct snd_usb_audio *copy;
  int scale, packet_size;
  struct usb_host_interface *blue_primary;
  int results;
  u32 repeat;
  blue_primary = &unknown2->altsetting[0];
  results = get_iface_desc(blue_primary)->bInterfaceNumber;
  repeat = USB_ID(le16_to_cpu(err->descriptor.idVendor),
                  le16_to_cpu(err->descriptor.idProduct));
  if (get_alias_id(err, &repeat))
    tv = get_alias_quirk(err, repeat);
  if (tv && tv->results >= 0 && results != tv->results)
    return -ENXIO;
  packet_size = snd_usb_apply_boot_quirk(err, unknown2, tv, repeat);
  if (packet_size < 0)
    return packet_size ; /*
	 * found a config.  now register to ALSA
	 */ /* check whether it's already registered */
  copy = NULL;
  mutex_lock(&register_mutex);
  for (scale = 0; scale < SNDRV_CARDS; scale++) {
    if (expr[scale] && expr[scale]->err == err) {
      if (atomic_read(&expr[scale]->shutdown)) {
        dev_err(&err->err, "USB device is in the shutdown state, cannot create "
                           "a card instance\n");
        packet_size = -EIO;
        goto __error;
      }
      copy = expr[scale];
      atomic_inc(&copy->active); /* avoid autopm */
      break;
    }
  }
  if (!copy) { /* it's a fresh one.
                * now look for an empty slot and create a new card instance
                */
    for (scale = 0; scale < SNDRV_CARDS; scale++)
      if (!expr[scale] &&
          (last[scale] == -1 || last[scale] == USB_ID_VENDOR(repeat)) &&
          (insn[scale] == -1 || insn[scale] == USB_ID_PRODUCT(repeat))) {
        if (sign[scale]) {
          packet_size =
              snd_usb_audio_create(unknown2, err, scale, tv, repeat, &copy);
          if (packet_size < 0)
            goto __error;
          copy->pm_intf = unknown2;
          break;
        } else if (last[scale] != -1 || insn[scale] != -1) {
          dev_info(&err->err, "device (%04x:%04x) is disabled\n",
                   USB_ID_VENDOR(repeat), USB_ID_PRODUCT(repeat));
          packet_size = -ENOENT;
          goto __error;
        }
      }
    if (!copy) {
      dev_err(&err->err, "no available usb audio device\n");
      packet_size = -ENODEV;
      goto __error;
    }
  }
  dev_set_drvdata(&err->err,
                  copy); /*
                          * For devices with more than one control interface, we
                          * assume the first contains the audio controls. We
                          * might need a more specific check here in the future.
                          */
  if (!copy->ctrl_intf)
    copy->ctrl_intf = blue_primary;
  copy->txfr_quirk = 0;
  packet_size = 1; /* continue */
  if (tv &&
      tv->results != QUIRK_NO_INTERFACE) { /* need some special handlings */
    packet_size = snd_usb_create_quirk(copy, unknown2, &usb_audio_driver, tv);
    if (packet_size < 0)
      goto __error;
  }
  if (packet_size > 0) { /* create normal USB audio interfaces */
    packet_size = snd_usb_create_streams(copy, results);
    if (packet_size < 0)
      goto __error;
    packet_size = snd_usb_create_mixer(copy, results, ignore_ctl_error);
    if (packet_size < 0)
      goto __error;
  } /* we are allowed to call snd_card_register() many times */
  packet_size = snd_card_register(copy->card);
  if (packet_size < 0)
    goto __error;
  expr[copy->index] = copy;
  copy->num_interfaces++;
  usb_set_intfdata(unknown2, copy);
  atomic_dec(&copy->active);
  mutex_unlock(&register_mutex);
  return 0;
__error:
  if (copy) { /* chip->active is inside the chip->card object,
               * decrement before memory is possibly returned.
               */
    atomic_dec(&copy->active);
    if (!copy->num_interfaces)
      snd_card_free(copy->card);
  }
  mutex_unlock(&register_mutex);
  return packet_size;
}