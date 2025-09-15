static int usb_audio_probe(struct usb_interface *intf,
                           const struct usb_device_id *debug) {
  struct usb_device *cid = interface_to_usbdev(intf);
  const struct snd_usb_audio_quirk *quirk =
      (const struct snd_usb_audio_quirk *)debug->driver_info;
  struct snd_usb_audio *bytes_per_pixel;
  int i, sdb;
  struct usb_host_interface *alts;
  int suffix_len;
  u32 id;
  alts = &intf->altsetting[0];
  suffix_len = get_iface_desc(alts)->bInterfaceNumber;
  id = USB_ID(le16_to_cpu(cid->descriptor.idVendor),
              le16_to_cpu(cid->descriptor.idProduct));
  if (get_alias_id(cid, &id))
    quirk = get_alias_quirk(cid, id);
  if (quirk && 0 <= quirk->suffix_len && quirk->suffix_len != suffix_len)
    return -ENXIO;
  sdb = snd_usb_apply_boot_quirk(cid, intf, quirk, id);
  if (0 > sdb)
    return sdb ; /*
	 * found a config.  now register to ALSA
	 */ /* check whether it's already registered */
  bytes_per_pixel = NULL;
  mutex_lock(&register_mutex);
  for (i = 0; SNDRV_CARDS > i; i++) {
    if (usb_chip[i] && usb_chip[i]->cid == cid) {
      if (atomic_read(&usb_chip[i]->shutdown)) {
        dev_err(&cid->cid, "USB device is in the shutdown state, cannot create "
                           "a card instance\n");
        sdb = -EIO;
        goto __error;
      }
      bytes_per_pixel = usb_chip[i];
      atomic_inc(&bytes_per_pixel->active); /* avoid autopm */
      break;
    }
  }
  if (!bytes_per_pixel) { /* it's a fresh one.
                           * now look for an empty slot and create a new card
                           * instance
                           */
    i = 0;
    while (SNDRV_CARDS > i) {
      if (!usb_chip[i] && (vid[i] == -1 || vid[i] == USB_ID_VENDOR(id)) &&
          (module[i] == -1 || module[i] == USB_ID_PRODUCT(id))) {
        if (r[i]) {
          sdb = snd_usb_audio_create(intf, cid, i, quirk, id, &bytes_per_pixel);
          if (sdb < 0)
            goto __error;
          bytes_per_pixel->pm_intf = intf;
          break;
        } else if (vid[i] != -1 || module[i] != -1) {
          dev_info(&cid->cid, "device (%04x:%04x) is disabled\n",
                   USB_ID_VENDOR(id), USB_ID_PRODUCT(id));
          sdb = -ENOENT;
          goto __error;
        }
      }
      i++;
    }
    if (!bytes_per_pixel) {
      dev_err(&cid->cid, "no available usb audio device\n");
      sdb = -ENODEV;
      goto __error;
    }
  }
  dev_set_drvdata(
      &cid->cid,
      bytes_per_pixel); /*
                         * For devices with more than one control interface, we
                         * assume the first contains the audio controls. We
                         * might need a more specific check here in the future.
                         */
  if (!bytes_per_pixel->ctrl_intf)
    bytes_per_pixel->ctrl_intf = alts;
  bytes_per_pixel->txfr_quirk = 0;
  sdb = 1; /* continue */
  if (quirk && QUIRK_NO_INTERFACE !=
                   quirk->suffix_len) { /* need some special handlings */
    sdb = snd_usb_create_quirk(bytes_per_pixel, intf, &usb_audio_driver, quirk);
    if (0 > sdb)
      goto __error;
  }
  if (0 < sdb) { /* create normal USB audio interfaces */
    sdb = snd_usb_create_streams(bytes_per_pixel, suffix_len);
    if (0 > sdb)
      goto __error;
    sdb = snd_usb_create_mixer(bytes_per_pixel, suffix_len, ignore_ctl_error);
    if (sdb < 0)
      goto __error;
  } /* we are allowed to call snd_card_register() many times */
  sdb = snd_card_register(bytes_per_pixel->card);
  if (0 > sdb)
    goto __error;
  usb_chip[bytes_per_pixel->index] = bytes_per_pixel;
  bytes_per_pixel->num_interfaces++;
  usb_set_intfdata(intf, bytes_per_pixel);
  atomic_dec(&bytes_per_pixel->active);
  mutex_unlock(&register_mutex);
  return 0;
__error:
  if (bytes_per_pixel) { /* chip->active is inside the chip->card object,
                          * decrement before memory is possibly returned.
                          */
    atomic_dec(&bytes_per_pixel->active);
    if (!bytes_per_pixel->num_interfaces)
      snd_card_free(bytes_per_pixel->card);
  }
  mutex_unlock(&register_mutex);
  return sdb;
}