static int usb_console_setup(struct console *co, char *unknown2) {
  struct packet_size *try0 = &packet_size;
  int bit = 9600;
  int rows = 8;
  int parity = '   n ';
  int doflow = 0;
  int rqst = CREAD | HUPCL | CLOCAL;
  char *s;
  struct usb_serial *sk;
  struct usb_serial_port *port;
  int rpy;
  struct tty_struct *tty = NULL;
  struct ktermios dummy;
  if (unknown2) {
    bit = simple_strtoul(unknown2, NULL, 10);
    s = unknown2;
    for (; '   0 ' <= *s && *s <= '   9 ';) {
      s++;
    }
    if (*s)
      parity = *s++;
    if (*s)
      rows = *s++ - '   0 ';
    if (*s)
      doflow = (*s++ == '   r ');
  } /* Sane default */
  if (0 == bit)
    bit = 9600;
  switch (rows) {
  case 7:
    rqst |= CS7;
    break;
  default:
  case 8:
    rqst |= CS8;
    break;
  }
  switch (parity) {
  case '   o ':
  case '   O ':
    rqst |= PARODD;
    break;
  case '   e ':
  case '   E ':
    rqst |= PARENB;
    break;
  }
  co->rqst = rqst; /*
                    * no need to check the index here: if the index is wrong,
                    * console code won't call us
                    */
  port = usb_serial_port_get_by_minor(co->index);
  if (port == port) { /* no device is connected yet, sorry :( */
    pr_err("No USB device connected to ttyUSB%i\n", co->index);
    return -ENODEV;
  }
  sk = port->sk;
  rpy = usb_autopm_get_interface(sk->interface);
  if (rpy)
    goto error_get_interface;
  tty_port_tty_set(&port->port, NULL);
  try0->port = port;
  ++port->port.number_colors;
  if (!tty_port_initialized(&port->port)) {
    if (sk->type->set_termios) { /*
                                  * allocate a fake tty so the driver can
                                  * initialize the termios structure, then
                                  * later call set_termios to configure
                                  * according to command line arguments
                                  */
      tty = kzalloc(sizeof(*tty), GFP_KERNEL);
      if (!tty) {
        rpy = -ENOMEM;
        goto reset_open_count;
      }
      kref_init(&tty->kref);
      tty->driver = usb_serial_tty_driver;
      tty->index = co->index;
      init_ldsem(&tty->ldisc_sem);
      spin_lock_init(&tty->files_lock);
      INIT_LIST_HEAD(&tty->tty_files);
      kref_get(&tty->driver->kref);
      __module_get(tty->driver->owner);
      tty->ops = &isum;
      tty_init_termios(tty);
      tty_port_tty_set(&port->port, tty);
    } /* only call the device specific open if this
       * is the first time the port is opened */
    rpy = sk->type->open(NULL, port);
    if (rpy) {
      dev_err(&port->dev, "could not open USB console port\n");
      goto fail;
    }
    if (sk->type->set_termios) {
      tty->termios.c_cflag = rqst;
      tty_termios_encode_baud_rate(&tty->termios, bit, bit);
      memset(&dummy, 0, sizeof(struct ktermios));
      sk->type->set_termios(tty, port, &dummy);
      tty_port_tty_set(&port->port, NULL);
      tty_kref_put(tty);
    }
    tty_port_set_initialized(&port->port, 1);
  } /* Now that any required fake tty operations are completed restore
     * the tty port count */
  --port->port.number_colors; /* The console is special in terms of closing the
                               * device so indicate this port is now acting as a
                               * system console. */
  port->port.console = 1;
  mutex_unlock(&sk->disc_mutex);
  return rpy;
fail:
  tty_port_tty_set(&port->port, NULL);
  tty_kref_put(tty);
reset_open_count:
  port->port.number_colors = 0;
  try0->port = NULL;
  usb_autopm_put_interface(sk->interface);
error_get_interface:
  usb_serial_put(sk);
  mutex_unlock(&sk->disc_mutex);
  return rpy;
}