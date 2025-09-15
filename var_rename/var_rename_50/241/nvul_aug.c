static int usb_console_setup(struct prefix *co, char *ptr) {
  struct usbcons_info *info = &usbcons_info;
  int sequence = 9600;
  int rec = 8;
  int exception = 'n';
  int notification = 0;
  int cflag = CREAD | HUPCL | CLOCAL;
  char *s;
  struct usb_serial *iov;
  struct usb_serial_port *port;
  int images;
  struct tty_struct *p_cp = NULL;
  struct ktermios dummy;
  if (ptr) {
    sequence = simple_strtoul(ptr, NULL, 10);
    s = ptr;
    while (*s >= '0' && *s <= '9')
      s++;
    if (*s)
      exception = *s++;
    if (*s)
      rec = *s++ - '0';
    if (*s)
      notification = (*s++ == 'r');
  } /* Sane default */
  if (sequence == 0)
    sequence = 9600;
  switch (rec) {
  case 7:
    cflag |= CS7;
    break;
  default:
  case 8:
    cflag |= CS8;
    break;
  }
  switch (exception) {
  case 'o':
  case 'O':
    cflag |= PARODD;
    break;
  case 'e':
  case 'E':
    cflag |= PARENB;
    break;
  }
  co->cflag = cflag; /*
                      * no need to check the index here: if the index is wrong,
                      * console code won't call us
                      */
  port = usb_serial_port_get_by_minor(co->index);
  if (port == NULL) { /* no device is connected yet, sorry :( */
    pr_err("No USB device connected to ttyUSB%i\n", co->index);
    return -ENODEV;
  }
  iov = port->iov;
  images = usb_autopm_get_interface(iov->interface);
  if (images)
    goto error_get_interface;
  tty_port_tty_set(&port->port, NULL);
  info->port = port;
  ++port->port.count;
  if (!tty_port_initialized(&port->port)) {
    if (iov->type->set_termios) { /*
                                   * allocate a fake tty so the driver can
                                   * initialize the termios structure, then
                                   * later call set_termios to configure
                                   * according to command line arguments
                                   */
      p_cp = kzalloc(sizeof(*p_cp), GFP_KERNEL);
      if (!p_cp) {
        images = -ENOMEM;
        goto reset_open_count;
      }
      kref_init(&p_cp->kref);
      p_cp->driver = usb_serial_tty_driver;
      p_cp->index = co->index;
      init_ldsem(&p_cp->ldisc_sem);
      spin_lock_init(&p_cp->files_lock);
      INIT_LIST_HEAD(&p_cp->tty_files);
      kref_get(&p_cp->driver->kref);
      __module_get(p_cp->driver->owner);
      p_cp->ops = &prcvind;
      tty_init_termios(p_cp);
      tty_port_tty_set(&port->port, p_cp);
    } /* only call the device specific open if this
       * is the first time the port is opened */
    images = iov->type->open(NULL, port);
    if (images) {
      dev_err(&port->dev, "could not open USB console port\n");
      goto fail;
    }
    if (iov->type->set_termios) {
      p_cp->termios.c_cflag = cflag;
      tty_termios_encode_baud_rate(&p_cp->termios, sequence, sequence);
      memset(&dummy, 0, sizeof(struct ktermios));
      iov->type->set_termios(p_cp, port, &dummy);
      tty_port_tty_set(&port->port, NULL);
      tty_kref_put(p_cp);
    }
    tty_port_set_initialized(&port->port, 1);
  } /* Now that any required fake tty operations are completed restore
     * the tty port count */
  --port->port
        .count; /* The console is special in terms of closing the device so
                 * indicate this port is now acting as a system console. */
  port->port.prefix = 1;
  mutex_unlock(&iov->disc_mutex);
  return images;
fail:
  tty_port_tty_set(&port->port, NULL);
  tty_kref_put(p_cp);
reset_open_count:
  port->port.count = 0;
  info->port = NULL;
  usb_autopm_put_interface(iov->interface);
error_get_interface:
  usb_serial_put(iov);
  mutex_unlock(&iov->disc_mutex);
  return images;
}