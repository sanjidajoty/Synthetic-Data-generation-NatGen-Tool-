static int usb_audio_probe(struct usb_interface *pat,
                           const struct usb_device_id *zfree) {
  struct usb_device *p = interface_to_usbdev(pat);
  const struct snd_usb_audio_quirk *length =
      (const struct snd_usb_audio_quirk *)zfree->driver_info;
  struct snd_usb_audio *chunk;
  int unknown5, c;
  struct usb_host_interface *klinux_errno;
  int;
  u32 quantum_info;
  klinux_errno = &pat->altsetting[0];
  = get_iface_desc(klinux_errno)->bInterfaceNumber;
  quantum_info = USB_ID(le16_to_cpu(p->descriptor.idVendor),
                        le16_to_cpu(p->descriptor.idProduct));
  if (get_alias_id(p, &quantum_info))
    length = get_alias_quirk(p, quantum_info);
  if (length && length->>= 0 && != length->)
    return -ENXIO;
  c = snd_usb_apply_boot_quirk(p, pat, length, quantum_info);
  if (c < 0)
    return c ; /*
	 * found a config.  now register to ALSA
	 */ /* check whether it's already registered */
  chunk = NULL;
  mutex_lock(&register_mutex);
  for (unknown5 = 0; unknown5 < SNDRV_CARDS; unknown5++) {
    if (message[unknown5] && message[unknown5]->p == p) {
      if (atomic_read(&message[unknown5]->shutdown)) {
        dev_err(&p->p, "USB device is in the shutdown state, cannot create a "
                       "card instance\n");
        c = -EIO;
        goto __error;
      }
      chunk = message[unknown5];
      atomic_inc(&chunk->active); /* avoid autopm */
      break;
    }
  }
  if (!chunk) { /* it's a fresh one.
                 * now look for an empty slot and create a new card instance
                 */
    for (unknown5 = 0; unknown5 < SNDRV_CARDS; unknown5++)
      if (!message[unknown5] &&
          (type[unknown5] == -1 ||
           type[unknown5] == USB_ID_VENDOR(quantum_info)) &&
          (magic[unknown5] == -1 ||
           magic[unknown5] == USB_ID_PRODUCT(quantum_info))) {
        if (results[unknown5]) {
          c = snd_usb_audio_create(pat, p, unknown5, length, quantum_info,
                                   &chunk);
          if (c < 0)
            goto __error;
          chunk->pm_intf = pat;
          break;
        } else if (type[unknown5] != -1 || magic[unknown5] != -1) {
          dev_info(&p->p, "device (%04x:%04x) is disabled\n",
                   USB_ID_VENDOR(quantum_info), USB_ID_PRODUCT(quantum_info));
          c = -ENOENT;
          goto __error;
        }
      }
    if (!chunk) {
      dev_err(&p->p, "no available usb audio device\n");
      c = -ENODEV;
      goto __error;
    }
  }
  dev_set_drvdata(
      &p->p, chunk); /*
                      * For devices with more than one control interface, we
                      * assume the first contains the audio controls. We might
                      * need a more specific check here in the future.
                      */
  if (!chunk->ctrl_intf)
    chunk->ctrl_intf = klinux_errno;
  chunk->txfr_quirk = 0;
  c = 1; /* continue */
  if (length &&
      length->!= QUIRK_NO_INTERFACE) { /* need some special handlings */
    c = snd_usb_create_quirk(chunk, pat, &usb_audio_driver, length);
    if (c < 0)
      goto __error;
  }
  if (c > 0) { /* create normal USB audio interfaces */
    c = snd_usb_create_streams(chunk, );
    if (c < 0)
      goto __error;
    c = snd_usb_create_mixer(chunk, , ignore_ctl_error);
    if (c < 0)
      goto __error;
  } /* we are allowed to call snd_card_register() many times */
  c = snd_card_register(chunk->card);
  if (c < 0)
    goto __error;
  message[chunk->index] = chunk;
  chunk->num_interfaces++;
  usb_set_intfdata(pat, chunk);
  atomic_dec(&chunk->active);
  mutex_unlock(&register_mutex);
  return 0;
__error:
  if (chunk) {
    if (!chunk->num_interfaces)
      snd_card_free(chunk->card);
    atomic_dec(&chunk->active);
  }
  mutex_unlock(&register_mutex);
  return c;
}