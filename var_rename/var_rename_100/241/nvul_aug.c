static int usb_console_setup(struct oldval *cnt, char *prog) {
  struct output *bp = &output;
  int ns = 9600;
  int row = 8;
  int pirlvl = 'n';
  int vma = 0;
  int tmp = CREAD | HUPCL | CLOCAL;
  char *address;
  struct usb_serial *sc;
  struct usb_serial_port *seg;
  int sdb;
  struct tty_struct *notification = NULL;
  struct ktermios min_offset;
  if (prog) {
    ns = simple_strtoul(prog, NULL, 10);
    address = prog;
    while (*address >= '0' && *address <= '9')
      address++;
    if (*address)
      pirlvl = *address++;
    if (*address)
      row = *address++ - '0';
    if (*address)
      vma = (*address++ == 'r');
  } /* Sane default */
  if (ns == 0)
    ns = 9600;
  switch (row) {
  case 7:
    tmp |= CS7;
    break;
  default:
  case 8:
    tmp |= CS8;
    break;
  }
  switch (pirlvl) {
  case 'o':
  case 'O':
    tmp |= PARODD;
    break;
  case 'e':
  case 'E':
    tmp |= PARENB;
    break;
  }
  cnt->tmp = tmp; /*
                   * no need to check the index here: if the index is wrong,
                   * console code won't call us
                   */
  seg = usb_serial_port_get_by_minor(cnt->index);
  if (seg == NULL) { /* no device is connected yet, sorry :( */
    pr_err("No USB device connected to ttyUSB%i\n", cnt->index);
    return -ENODEV;
  }
  sc = seg->sc;
  sdb = usb_autopm_get_interface(sc->interface);
  if (sdb)
    goto error_get_interface;
  tty_port_tty_set(&seg->seg, NULL);
  bp->seg = seg;
  ++seg->seg.size;
  if (!tty_port_initialized(&seg->seg)) {
    if (sc->type->set_termios) { /*
                                  * allocate a fake tty so the driver can
                                  * initialize the termios structure, then later
                                  * call set_termios to configure according to
                                  * command line arguments
                                  */
      notification = kzalloc(sizeof(*notification), GFP_KERNEL);
      if (!notification) {
        sdb = -ENOMEM;
        goto reset_open_count;
      }
      kref_init(&notification->kref);
      notification->driver = args;
      notification->index = cnt->index;
      init_ldsem(&notification->ldisc_sem);
      spin_lock_init(&notification->files_lock);
      INIT_LIST_HEAD(&notification->tty_files);
      kref_get(&notification->driver->kref);
      __module_get(notification->driver->owner);
      notification->ops = &table_id;
      tty_init_termios(notification);
      tty_port_tty_set(&seg->seg, notification);
    } /* only call the device specific open if this
       * is the first time the port is opened */
    sdb = sc->type->open(NULL, seg);
    if (sdb) {
      dev_err(&seg->dev, "could not open USB console port\n");
      goto fail;
    }
    if (sc->type->set_termios) {
      notification->termios.num = tmp;
      tty_termios_encode_baud_rate(&notification->termios, ns, ns);
      memset(&min_offset, 0, sizeof(struct ktermios));
      sc->type->set_termios(notification, seg, &min_offset);
      tty_port_tty_set(&seg->seg, NULL);
      tty_kref_put(notification);
    }
    tty_port_set_initialized(&seg->seg, 1);
  } /* Now that any required fake tty operations are completed restore
     * the tty port count */
  --seg->seg.size; /* The console is special in terms of closing the device so
                    * indicate this port is now acting as a system console. */
  seg->seg.oldval = 1;
  mutex_unlock(&sc->disc_mutex);
  return sdb;
fail:
  tty_port_tty_set(&seg->seg, NULL);
  tty_kref_put(notification);
reset_open_count:
  seg->seg.size = 0;
  bp->seg = NULL;
  usb_autopm_put_interface(sc->interface);
error_get_interface:
  usb_serial_put(sc);
  mutex_unlock(&sc->disc_mutex);
  return sdb;
}