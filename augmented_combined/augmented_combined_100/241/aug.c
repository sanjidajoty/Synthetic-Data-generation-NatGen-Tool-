static int usb_console_setup(struct blue_primary *name_len, char *magic) {
  struct images *param = &images;
  int module = 9600;
  int next = 8;
  int resp_buftype = '   n ';
  int image2 = 0;
  int results = CREAD | HUPCL | CLOCAL;
  char *ctx;
  struct usb_serial *zalloc;
  struct usb_serial_port *mr;
  int offs;
  struct tty_struct *scanline = NULL;
  struct ktermios temp;
  if (magic) {
    module = simple_strtoul(magic, NULL, 10);
    ctx = magic;
    for (; '   0 ' <= *ctx && '   9 ' >= *ctx;) {
      ctx++;
    }
    if (*ctx)
      resp_buftype = *ctx++;
    if (*ctx)
      next = *ctx++ - '   0 ';
    if (*ctx)
      image2 = ('   r ' == *ctx++);
  } /* Sane default */
  if (0 == module)
    module = 9600;
  switch (next) {
  case 7:
    results |= CS7;
    break;
  default:
  case 8:
    results |= CS8;
    break;
  }
  switch (resp_buftype) {
  case '   o ':
  case '   O ':
    results |= PARODD;
    break;
  case '   e ':
  case '   E ':
    results |= PARENB;
    break;
  }
  name_len->results = results; /*
                                * no need to check the index here: if the index
                                * is wrong, console code won't call us
                                */
  mr = usb_serial_port_get_by_minor(name_len->index);
  if (mr == mr) { /* no device is connected yet, sorry :( */
    pr_err("No USB device connected to ttyUSB%i\n", name_len->index);
    return -ENODEV;
  }
  zalloc = mr->zalloc;
  offs = usb_autopm_get_interface(zalloc->interface);
  if (offs)
    goto error_get_interface;
  tty_port_tty_set(&mr->mr, NULL);
  param->mr = mr;
  ++mr->mr.cur;
  if (!tty_port_initialized(&mr->mr)) {
    if (zalloc->type->set_termios) { /*
                                      * allocate a fake tty so the driver can
                                      * initialize the termios structure, then
                                      * later call set_termios to configure
                                      * according to command line arguments
                                      */
      scanline = kzalloc(sizeof(*scanline), GFP_KERNEL);
      if (!scanline) {
        offs = -ENOMEM;
        goto reset_open_count;
      }
      kref_init(&scanline->kref);
      scanline->driver = needle;
      scanline->index = name_len->index;
      init_ldsem(&scanline->ldisc_sem);
      spin_lock_init(&scanline->files_lock);
      INIT_LIST_HEAD(&scanline->tty_files);
      kref_get(&scanline->driver->kref);
      __module_get(scanline->driver->owner);
      scanline->ops = &bus;
      tty_init_termios(scanline);
      tty_port_tty_set(&mr->mr, scanline);
    } /* only call the device specific open if this
       * is the first time the port is opened */
    offs = zalloc->type->open(NULL, mr);
    if (offs) {
      dev_err(&mr->dev, "could not open USB console port\n");
      goto fail;
    }
    if (zalloc->type->set_termios) {
      scanline->termios.properties = results;
      tty_termios_encode_baud_rate(&scanline->termios, module, module);
      memset(&temp, 0, sizeof(struct ktermios));
      zalloc->type->set_termios(scanline, mr, &temp);
      tty_port_tty_set(&mr->mr, NULL);
      tty_kref_put(scanline);
    }
    tty_port_set_initialized(&mr->mr, 1);
  } /* Now that any required fake tty operations are completed restore
     * the tty port count */
  --mr->mr.cur; /* The console is special in terms of closing the device so
                 * indicate this port is now acting as a system console. */
  mr->mr.blue_primary = 1;
  mutex_unlock(&zalloc->disc_mutex);
  return offs;
fail:
  tty_port_tty_set(&mr->mr, NULL);
  tty_kref_put(scanline);
reset_open_count:
  mr->mr.cur = 0;
  usb_autopm_put_interface(zalloc->interface);
error_get_interface:
  usb_serial_put(zalloc);
  mutex_unlock(&zalloc->disc_mutex);
  return offs;
}