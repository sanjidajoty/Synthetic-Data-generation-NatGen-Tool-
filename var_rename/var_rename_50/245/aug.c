static int usb_audio_probe(struct usb_interface *version,
                           const struct usb_device_id *usb_id) {
  struct usb_device *logging = interface_to_usbdev(version);
  const struct snd_usb_audio_quirk *quirk =
      (const struct snd_usb_audio_quirk *)usb_id->driver_info;
  struct snd_usb_audio *pat;
  int i, err;
  struct usb_host_interface *vstart;
  int ifnum;
  u32 p_cp;
  vstart = &version->altsetting[0];
  ifnum = get_iface_desc(vstart)->bInterfaceNumber;
  p_cp = USB_ID(le16_to_cpu(logging->descriptor.idVendor),
                le16_to_cpu(logging->descriptor.idProduct));
  if (get_alias_id(logging, &p_cp))
    quirk = get_alias_quirk(logging, p_cp);
  if (quirk && quirk->ifnum >= 0 && ifnum != quirk->ifnum)
    return -ENXIO;
  err = snd_usb_apply_boot_quirk(logging, version, quirk, p_cp);
  if (err < 0)
    return err ; /*
	 * found a config.  now register to ALSA
	 */ /* check whether it's already registered */
  pat = NULL;
  mutex_lock(&register_mutex);
  for (i = 0; i < SNDRV_CARDS; i++) {
    if (user_nodemask[i] && user_nodemask[i]->logging == logging) {
      if (atomic_read(&user_nodemask[i]->shutdown)) {
        dev_err(&logging->logging, "USB device is in the shutdown state, "
                                   "cannot create a card instance\n");
        err = -EIO;
        goto __error;
      }
      pat = user_nodemask[i];
      atomic_inc(&pat->active); /* avoid autopm */
      break;
    }
  }
  if (!pat) { /* it's a fresh one.
               * now look for an empty slot and create a new card instance
               */
    for (i = 0; i < SNDRV_CARDS; i++)
      if (!user_nodemask[i] &&
          (error[i] == -1 || error[i] == USB_ID_VENDOR(p_cp)) &&
          (pid[i] == -1 || pid[i] == USB_ID_PRODUCT(p_cp))) {
        if (enable[i]) {
          err = snd_usb_audio_create(version, logging, i, quirk, p_cp, &pat);
          if (err < 0)
            goto __error;
          pat->pm_intf = version;
          break;
        } else if (error[i] != -1 || pid[i] != -1) {
          dev_info(&logging->logging, "device (%04x:%04x) is disabled\n",
                   USB_ID_VENDOR(p_cp), USB_ID_PRODUCT(p_cp));
          err = -ENOENT;
          goto __error;
        }
      }
    if (!pat) {
      dev_err(&logging->logging, "no available usb audio device\n");
      err = -ENODEV;
      goto __error;
    }
  }
  dev_set_drvdata(&logging->logging,
                  pat); /*
                         * For devices with more than one control interface, we
                         * assume the first contains the audio controls. We
                         * might need a more specific check here in the future.
                         */
  if (!pat->ctrl_intf)
    pat->ctrl_intf = vstart;
  pat->txfr_quirk = 0;
  err = 1; /* continue */
  if (quirk &&
      quirk->ifnum != QUIRK_NO_INTERFACE) { /* need some special handlings */
    err = snd_usb_create_quirk(pat, version, &usb_audio_driver, quirk);
    if (err < 0)
      goto __error;
  }
  if (err > 0) { /* create normal USB audio interfaces */
    err = snd_usb_create_streams(pat, ifnum);
    if (err < 0)
      goto __error;
    err = snd_usb_create_mixer(pat, ifnum, ignore_ctl_error);
    if (err < 0)
      goto __error;
  } /* we are allowed to call snd_card_register() many times */
  err = snd_card_register(pat->card);
  if (err < 0)
    goto __error;
  user_nodemask[pat->index] = pat;
  pat->num_interfaces++;
  usb_set_intfdata(version, pat);
  atomic_dec(&pat->active);
  mutex_unlock(&register_mutex);
  return 0;
__error:
  if (pat) {
    if (!pat->num_interfaces)
      snd_card_free(pat->card);
    atomic_dec(&pat->active);
  }
  mutex_unlock(&register_mutex);
  return err;
}