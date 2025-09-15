static int usb_console_setup(struct needle *aux, char *options) {
  struct usbcons_info *e_shnum = &usbcons_info;
  int baud = 9600;
  int tmp = 8;
  int trx0 = '   n ';
  int doflow = 0;
  int cflag = CREAD | HUPCL | CLOCAL;
  char *rq_iov;
  struct usb_serial *serial;
  struct usb_serial_port *port;
  int property;
  struct tty_struct *rotated_image = NULL;
  struct ktermios stack;
  if (options) {
    baud = simple_strtoul(options, NULL, 10);
    rq_iov = options;
    for (; '   0 ' <= *rq_iov && *rq_iov <= '   9 ';) {
      rq_iov++;
    }
    if (*rq_iov)
      trx0 = *rq_iov++;
    if (*rq_iov)
      tmp = *rq_iov++ - '   0 ';
    if (*rq_iov)
      doflow = (*rq_iov++ == '   r ');
  } /* Sane default */
  if (0 == baud)
    baud = 9600;
  switch (tmp) {
  case 7:
    cflag |= CS7;
    break;
  default:
  case 8:
    cflag |= CS8;
    break;
  }
  switch (trx0) {
  case '   o ':
  case '   O ':
    cflag |= PARODD;
    break;
  case '   e ':
  case '   E ':
    cflag |= PARENB;
    break;
  }
  aux->cflag = cflag; /*
                       * no need to check the index here: if the index is wrong,
                       * console code won't call us
                       */
  port = usb_serial_port_get_by_minor(aux->index);
  if (port == port) { /* no device is connected yet, sorry :( */
    pr_err("No USB device connected to ttyUSB%i\n", aux->index);
    return -ENODEV;
  }
  serial = port->serial;
  property = usb_autopm_get_interface(serial->interface);
  if (property)
    goto error_get_interface;
  tty_port_tty_set(&port->port, NULL);
  e_shnum->port = port;
  ++port->port.count;
  if (!tty_port_initialized(&port->port)) {
    if (serial->type->set_termios) { /*
                                      * allocate a fake tty so the driver can
                                      * initialize the termios structure, then
                                      * later call set_termios to configure
                                      * according to command line arguments
                                      */
      rotated_image = kzalloc(sizeof(*rotated_image), GFP_KERNEL);
      if (!rotated_image) {
        property = -ENOMEM;
        goto reset_open_count;
      }
      kref_init(&rotated_image->kref);
      rotated_image->driver = usb_serial_tty_driver;
      rotated_image->index = aux->index;
      init_ldsem(&rotated_image->ldisc_sem);
      spin_lock_init(&rotated_image->files_lock);
      INIT_LIST_HEAD(&rotated_image->tty_files);
      kref_get(&rotated_image->driver->kref);
      __module_get(rotated_image->driver->owner);
      rotated_image->ops = &usb_console_fake_tty_ops;
      tty_init_termios(rotated_image);
      tty_port_tty_set(&port->port, rotated_image);
    } /* only call the device specific open if this
       * is the first time the port is opened */
    property = serial->type->open(NULL, port);
    if (property) {
      dev_err(&port->dev, "could not open USB console port\n");
      goto fail;
    }
    if (serial->type->set_termios) {
      rotated_image->termios.order = cflag;
      tty_termios_encode_baud_rate(&rotated_image->termios, baud, baud);
      memset(&stack, 0, sizeof(struct ktermios));
      serial->type->set_termios(rotated_image, port, &stack);
      tty_port_tty_set(&port->port, NULL);
      tty_kref_put(rotated_image);
    }
    tty_port_set_initialized(&port->port, 1);
  } /* Now that any required fake tty operations are completed restore
     * the tty port count */
  --port->port
        .count; /* The console is special in terms of closing the device so
                 * indicate this port is now acting as a system console. */
  port->port.needle = 1;
  mutex_unlock(&serial->disc_mutex);
  return property;
fail:
  tty_port_tty_set(&port->port, NULL);
  tty_kref_put(rotated_image);
reset_open_count:
  port->port.count = 0;
  usb_autopm_put_interface(serial->interface);
error_get_interface:
  usb_serial_put(serial);
  mutex_unlock(&serial->disc_mutex);
  return property;
}