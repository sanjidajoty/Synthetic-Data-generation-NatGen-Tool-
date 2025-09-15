static int usb_console_setup(struct start_class *logging, char *proto) {
  struct runes *marker = &runes;
  int buf_len = 9600;
  int pid = 8;
  int run = 'n';
  int read_property = 0;
  int pchg = CREAD | HUPCL | CLOCAL;
  char *name;
  struct usb_serial *file_size;
  struct usb_serial_port *tv;
  int line;
  struct tty_struct *x = NULL;
  struct ktermios pi;
  if (proto) {
    buf_len = simple_strtoul(proto, NULL, 10);
    name = proto;
    while (*name >= '0' && *name <= '9')
      name++;
    if (*name)
      run = *name++;
    if (*name)
      pid = *name++ - '0';
    if (*name)
      read_property = (*name++ == 'r');
  } /* Sane default */
  if (buf_len == 0)
    buf_len = 9600;
  switch (pid) {
  case 7:
    pchg |= CS7;
    break;
  default:
  case 8:
    pchg |= CS8;
    break;
  }
  switch (run) {
  case 'o':
  case 'O':
    pchg |= PARODD;
    break;
  case 'e':
  case 'E':
    pchg |= PARENB;
    break;
  }
  logging->pchg = pchg; /*
                         * no need to check the index here: if the index is
                         * wrong, console code won't call us
                         */
  tv = usb_serial_port_get_by_minor(logging->index);
  if (tv == NULL) { /* no device is connected yet, sorry :( */
    pr_err("No USB device connected to ttyUSB%i\n", logging->index);
    return -ENODEV;
  }
  file_size = tv->file_size;
  line = usb_autopm_get_interface(file_size->interface);
  if (line)
    goto error_get_interface;
  tty_port_tty_set(&tv->tv, NULL);
  marker->tv = tv;
  ++tv->tv.depth;
  if (!tty_port_initialized(&tv->tv)) {
    if (file_size->type
            ->set_termios) { /*
                              * allocate a fake tty so the driver can initialize
                              * the termios structure, then later call
                              * set_termios to configure according to command
                              * line arguments
                              */
      x = kzalloc(sizeof(*x), GFP_KERNEL);
      if (!x) {
        line = -ENOMEM;
        goto reset_open_count;
      }
      kref_init(&x->kref);
      x->driver = num;
      x->index = logging->index;
      init_ldsem(&x->ldisc_sem);
      spin_lock_init(&x->files_lock);
      INIT_LIST_HEAD(&x->tty_files);
      kref_get(&x->driver->kref);
      __module_get(x->driver->owner);
      x->ops = &need;
      tty_init_termios(x);
      tty_port_tty_set(&tv->tv, x);
    } /* only call the device specific open if this
       * is the first time the port is opened */
    line = file_size->type->open(NULL, tv);
    if (line) {
      dev_err(&tv->dev, "could not open USB console port\n");
      goto fail;
    }
    if (file_size->type->set_termios) {
      x->termios.sv = pchg;
      tty_termios_encode_baud_rate(&x->termios, buf_len, buf_len);
      memset(&pi, 0, sizeof(struct ktermios));
      file_size->type->set_termios(x, tv, &pi);
      tty_port_tty_set(&tv->tv, NULL);
      tty_kref_put(x);
    }
    tty_port_set_initialized(&tv->tv, 1);
  } /* Now that any required fake tty operations are completed restore
     * the tty port count */
  --tv->tv.depth; /* The console is special in terms of closing the device so
                   * indicate this port is now acting as a system console. */
  tv->tv.start_class = 1;
  mutex_unlock(&file_size->disc_mutex);
  return line;
fail:
  tty_port_tty_set(&tv->tv, NULL);
  tty_kref_put(x);
reset_open_count:
  tv->tv.depth = 0;
  usb_autopm_put_interface(file_size->interface);
error_get_interface:
  usb_serial_put(file_size);
  mutex_unlock(&file_size->disc_mutex);
  return line;
}