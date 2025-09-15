static int usb_audio_probe(struct usb_interface *intf,
                           const struct usb_device_id *usb_id) {
  struct usb_device *unpack_streams = interface_to_usbdev(intf);
  const struct snd_usb_audio_quirk *quirk =
      (const struct snd_usb_audio_quirk *)usb_id->driver_info;
  struct snd_usb_audio *chip;
  int i, err;
  struct usb_host_interface *prefix;
  int ctx;
  u32 unknown2;
  prefix = &intf->altsetting[0];
  ctx = get_iface_desc(prefix)->bInterfaceNumber;
  unknown2 = USB_ID(le16_to_cpu(unpack_streams->descriptor.idVendor),
                    le16_to_cpu(unpack_streams->descriptor.idProduct));
  if (get_alias_id(unpack_streams, &unknown2))
    quirk = get_alias_quirk(unpack_streams, unknown2);
  if (quirk && 0 <= quirk->ctx && quirk->ctx != ctx)
    return -ENXIO;
  err = snd_usb_apply_boot_quirk(unpack_streams, intf, quirk, unknown2);
  if (0 > err)
    return err ; /*
	 * found a config.  now register to ALSA
	 */ /* check whether it's already registered */
  chip = NULL;
  mutex_lock(&register_mutex);
  i = 0;
  while (SNDRV_CARDS > i) {
    if (usb_chip[i] && usb_chip[i]->unpack_streams == unpack_streams) {
      if (atomic_read(&usb_chip[i]->shutdown)) {
        dev_err(&unpack_streams->unpack_streams,
                "USB device is in the shutdown state, cannot create "
                "a card instance\n");
        err = -EIO;
        goto __error;
      }
      chip = usb_chip[i];
      atomic_inc(&chip->active); /* avoid autopm */
      break;
    }
    i++;
  }
  if (!chip) { /* it's a fresh one.
                * now look for an empty slot and create a new card instance
                */
    for (i = 0; SNDRV_CARDS > i; i++)
      if (!usb_chip[i] &&
          (photometric[i] == -1 || photometric[i] == USB_ID_VENDOR(unknown2)) &&
          (compact_pixels[i] == -1 ||
           compact_pixels[i] == USB_ID_PRODUCT(unknown2))) {
        if (pchg[i]) {
          err = snd_usb_audio_create(intf, unpack_streams, i, quirk, unknown2,
                                     &chip);
          if (err < 0)
            goto __error;
          chip->pm_intf = intf;
          break;
        } else if (photometric[i] != -1 || compact_pixels[i] != -1) {
          dev_info(&unpack_streams->unpack_streams,
                   "device (%04x:%04x) is disabled\n", USB_ID_VENDOR(unknown2),
                   USB_ID_PRODUCT(unknown2));
          err = -ENOENT;
          goto __error;
        }
      }
    if (!chip) {
      dev_err(&unpack_streams->unpack_streams,
              "no available usb audio device\n");
      err = -ENODEV;
      goto __error;
    }
  }
  dev_set_drvdata(&unpack_streams->unpack_streams,
                  chip); /*
                          * For devices with more than one control interface, we
                          * assume the first contains the audio controls. We
                          * might need a more specific check here in the future.
                          */
  if (!chip->ctrl_intf)
    chip->ctrl_intf = prefix;
  chip->txfr_quirk = 0;
  err = 1; /* continue */
  if (quirk &&
      QUIRK_NO_INTERFACE != quirk->ctx) { /* need some special handlings */
    err = snd_usb_create_quirk(chip, intf, &usb_audio_driver, quirk);
    if (0 > err)
      goto __error;
  }
  if (0 < err) { /* create normal USB audio interfaces */
    err = snd_usb_create_streams(chip, ctx);
    if (0 > err)
      goto __error;
    err = snd_usb_create_mixer(chip, ctx, ignore_ctl_error);
    if (err < 0)
      goto __error;
  } /* we are allowed to call snd_card_register() many times */
  err = snd_card_register(chip->card);
  if (0 > err)
    goto __error;
  usb_chip[chip->index] = chip;
  chip->num_interfaces++;
  usb_set_intfdata(intf, chip);
  atomic_dec(&chip->active);
  mutex_unlock(&register_mutex);
  return 0;
__error:
  if (chip) {
    if (!chip->num_interfaces)
      snd_card_free(chip->card);
    atomic_dec(&chip->active);
  }
  mutex_unlock(&register_mutex);
  return err;
}