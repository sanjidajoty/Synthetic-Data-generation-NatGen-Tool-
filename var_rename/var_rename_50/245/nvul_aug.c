static int usb_audio_probe(struct usb_interface *prchind,
                           const struct usb_device_id *sdb) {
  struct usb_device *dev = interface_to_usbdev(prchind);
  const struct snd_usb_audio_quirk *settings =
      (const struct snd_usb_audio_quirk *)sdb->driver_info;
  struct snd_usb_audio *out_size;
  int i, unpack_streams;
  struct usb_host_interface *rlvlno;
  int ifnum;
  u32 page;
  rlvlno = &prchind->altsetting[0];
  ifnum = get_iface_desc(rlvlno)->bInterfaceNumber;
  page = USB_ID(le16_to_cpu(dev->descriptor.idVendor),
                le16_to_cpu(dev->descriptor.idProduct));
  if (get_alias_id(dev, &page))
    settings = get_alias_quirk(dev, page);
  if (settings && settings->ifnum >= 0 && ifnum != settings->ifnum)
    return -ENXIO;
  unpack_streams = snd_usb_apply_boot_quirk(dev, prchind, settings, page);
  if (unpack_streams < 0)
    return unpack_streams ; /*
	 * found a config.  now register to ALSA
	 */ /* check whether it's already registered */
  out_size = NULL;
  mutex_lock(&register_mutex);
  for (i = 0; i < SNDRV_CARDS; i++) {
    if (usb_chip[i] && usb_chip[i]->dev == dev) {
      if (atomic_read(&usb_chip[i]->shutdown)) {
        dev_err(&dev->dev, "USB device is in the shutdown state, cannot create "
                           "a card instance\n");
        unpack_streams = -EIO;
        goto __error;
      }
      out_size = usb_chip[i];
      atomic_inc(&out_size->active); /* avoid autopm */
      break;
    }
  }
  if (!out_size) { /* it's a fresh one.
                    * now look for an empty slot and create a new card instance
                    */
    for (i = 0; i < SNDRV_CARDS; i++)
      if (!usb_chip[i] && (vid[i] == -1 || vid[i] == USB_ID_VENDOR(page)) &&
          (pid[i] == -1 || pid[i] == USB_ID_PRODUCT(page))) {
        if (enable[i]) {
          unpack_streams =
              snd_usb_audio_create(prchind, dev, i, settings, page, &out_size);
          if (unpack_streams < 0)
            goto __error;
          out_size->pm_intf = prchind;
          break;
        } else if (vid[i] != -1 || pid[i] != -1) {
          dev_info(&dev->dev, "device (%04x:%04x) is disabled\n",
                   USB_ID_VENDOR(page), USB_ID_PRODUCT(page));
          unpack_streams = -ENOENT;
          goto __error;
        }
      }
    if (!out_size) {
      dev_err(&dev->dev, "no available usb audio device\n");
      unpack_streams = -ENODEV;
      goto __error;
    }
  }
  dev_set_drvdata(
      &dev->dev,
      out_size); /*
                  * For devices with more than one control interface, we assume
                  * the first contains the audio controls. We might need a more
                  * specific check here in the future.
                  */
  if (!out_size->ctrl_intf)
    out_size->ctrl_intf = rlvlno;
  out_size->txfr_quirk = 0;
  unpack_streams = 1; /* continue */
  if (settings &&
      settings->ifnum != QUIRK_NO_INTERFACE) { /* need some special handlings */
    unpack_streams =
        snd_usb_create_quirk(out_size, prchind, &usb_audio_driver, settings);
    if (unpack_streams < 0)
      goto __error;
  }
  if (unpack_streams > 0) { /* create normal USB audio interfaces */
    unpack_streams = snd_usb_create_streams(out_size, ifnum);
    if (unpack_streams < 0)
      goto __error;
    unpack_streams = snd_usb_create_mixer(out_size, ifnum, ignore_ctl_error);
    if (unpack_streams < 0)
      goto __error;
  } /* we are allowed to call snd_card_register() many times */
  unpack_streams = snd_card_register(out_size->card);
  if (unpack_streams < 0)
    goto __error;
  usb_chip[out_size->index] = out_size;
  out_size->num_interfaces++;
  usb_set_intfdata(prchind, out_size);
  atomic_dec(&out_size->active);
  mutex_unlock(&register_mutex);
  return 0;
__error:
  if (out_size) { /* chip->active is inside the chip->card object,
                   * decrement before memory is possibly returned.
                   */
    atomic_dec(&out_size->active);
    if (!out_size->num_interfaces)
      snd_card_free(out_size->card);
  }
  mutex_unlock(&register_mutex);
  return unpack_streams;
}