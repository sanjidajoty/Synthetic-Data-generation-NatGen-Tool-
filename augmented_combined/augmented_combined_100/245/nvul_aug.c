static int usb_audio_probe(struct usb_interface *samples_per_pixel,
                           const struct usb_device_id *one) {
  struct usb_device *buff = interface_to_usbdev(samples_per_pixel);
  const struct snd_usb_audio_quirk *data_size =
      (const struct snd_usb_audio_quirk *)one->driver_info;
  struct snd_usb_audio *nl;
  int position, endp;
  struct usb_host_interface *next_in;
  int total_len;
  u32 mod;
  next_in = &samples_per_pixel->altsetting[0];
  total_len = get_iface_desc(next_in)->bInterfaceNumber;
  mod = USB_ID(le16_to_cpu(buff->descriptor.idVendor),
               le16_to_cpu(buff->descriptor.idProduct));
  if (get_alias_id(buff, &mod))
    data_size = get_alias_quirk(buff, mod);
  if (data_size && 0 <= data_size->total_len &&
      data_size->total_len != total_len)
    return -ENXIO;
  endp = snd_usb_apply_boot_quirk(buff, samples_per_pixel, data_size, mod);
  if (0 > endp)
    return endp ; /*
	 * found a config.  now register to ALSA
	 */ /* check whether it's already registered */
  nl = NULL;
  mutex_lock(&register_mutex);
  for (position = 0; SNDRV_CARDS > position; position++) {
    if (nbytes[position] && buff == nbytes[position]->buff) {
      if (atomic_read(&nbytes[position]->shutdown)) {
        dev_err(&buff->buff,
                "USB device is in the shutdown state, cannot create "
                "a card instance\n");
        endp = -EIO;
        goto __error;
      }
      nl = nbytes[position];
      atomic_inc(&nl->active); /* avoid autopm */
      break;
    }
  }
  if (!nl) { /* it's a fresh one.
              * now look for an empty slot and create a new card instance
              */
    position = 0;
    while (SNDRV_CARDS > position) {
      if (!nbytes[position] &&
          (-1 == pixels[position] || USB_ID_VENDOR(mod) == pixels[position]) &&
          (-1 == sg[position] || USB_ID_PRODUCT(mod) == sg[position])) {
        if (need[position]) {
          endp = snd_usb_audio_create(samples_per_pixel, buff, position,
                                      data_size, mod, &nl);
          if (0 > endp)
            goto __error;
          nl->pm_intf = samples_per_pixel;
          break;
        } else if (-1 != pixels[position] || -1 != sg[position]) {
          dev_info(&buff->buff, "device (%04x:%04x) is disabled\n",
                   USB_ID_VENDOR(mod), USB_ID_PRODUCT(mod));
          endp = -ENOENT;
          goto __error;
        }
      }
      position++;
    }
    if (!nl) {
      dev_err(&buff->buff, "no available usb audio device\n");
      endp = -ENODEV;
      goto __error;
    }
  }
  dev_set_drvdata(&buff->buff,
                  nl); /*
                        * For devices with more than one control interface, we
                        * assume the first contains the audio controls. We
                        * might need a more specific check here in the future.
                        */
  if (!nl->ctrl_intf)
    nl->ctrl_intf = next_in;
  nl->txfr_quirk = 0;
  endp = 1; /* continue */
  if (data_size && QUIRK_NO_INTERFACE !=
                       data_size->total_len) { /* need some special handlings */
    endp = snd_usb_create_quirk(nl, samples_per_pixel, &usb_audio_driver,
                                data_size);
    if (0 > endp)
      goto __error;
  }
  if (0 < endp) { /* create normal USB audio interfaces */
    endp = snd_usb_create_streams(nl, total_len);
    if (0 > endp)
      goto __error;
    endp = snd_usb_create_mixer(nl, total_len, ignore_ctl_error);
    if (0 > endp)
      goto __error;
  } /* we are allowed to call snd_card_register() many times */
  endp = snd_card_register(nl->card);
  if (0 > endp)
    goto __error;
  nbytes[nl->index] = nl;
  nl->num_interfaces++;
  usb_set_intfdata(samples_per_pixel, nl);
  atomic_dec(&nl->active);
  mutex_unlock(&register_mutex);
  return 0;
__error:
  if (nl) { /* chip->active is inside the chip->card object,
             * decrement before memory is possibly returned.
             */
    atomic_dec(&nl->active);
    if (!nl->num_interfaces)
      snd_card_free(nl->card);
  }
  mutex_unlock(&register_mutex);
  return endp;
}